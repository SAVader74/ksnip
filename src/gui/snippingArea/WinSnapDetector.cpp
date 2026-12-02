/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "WinSnapDetector.h"

#include <QElapsedTimer>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#include <objbase.h>
#include <uiautomation.h>

namespace {

const int MinimumBoxSize = 8;
const qint64 UiaBudgetMs = 150;
const int MaxDepth = 40;

template <typename T>
void safeRelease(T *&ptr)
{
	if (ptr != nullptr) {
		ptr->Release();
		ptr = nullptr;
	}
}

QRect toQRect(const RECT &r)
{
	return QRect(r.left, r.top, r.right - r.left, r.bottom - r.top);
}

struct WindowSearch
{
	POINT point;
	DWORD ownProcessId;
	HWND result;
};

BOOL CALLBACK findWindowProc(HWND hwnd, LPARAM param)
{
	auto search = reinterpret_cast<WindowSearch *>(param);

	if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) {
		return TRUE;
	}

	// Never snap to our own overlay or other ksnip windows
	DWORD processId = 0;
	GetWindowThreadProcessId(hwnd, &processId);
	if (processId == search->ownProcessId) {
		return TRUE;
	}

	// Skip windows that are technically visible but hidden by Windows (e.g. other virtual desktops)
	DWORD cloaked = 0;
	if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
		return TRUE;
	}

	// Click-through windows (overlays, tooltips of other tools) are not real boxes
	auto exStyle = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
	if ((exStyle & WS_EX_TRANSPARENT) != 0) {
		return TRUE;
	}

	RECT frame;
	if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &frame, sizeof(RECT)))) {
		if (!GetWindowRect(hwnd, &frame)) {
			return TRUE;
		}
	}

	if (PtInRect(&frame, search->point)) {
		search->result = hwnd;
		return FALSE;
	}

	return TRUE;
}

// Top level window under the point, in z-order, ignoring our own windows
HWND findTopLevelWindow(const POINT &point)
{
	WindowSearch search{point, GetCurrentProcessId(), nullptr};
	EnumWindows(findWindowProc, reinterpret_cast<LPARAM>(&search));
	return search.result;
}

QRect windowRect(HWND hwnd)
{
	RECT frame;
	if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &frame, sizeof(RECT)))) {
		GetWindowRect(hwnd, &frame);
	}
	return toQRect(frame);
}

/*
 * Walks down the accessibility tree of the window (the same information screen
 * readers use) always choosing the smallest child that contains the point.
 */
QRect findInnerBox(IUIAutomation *automation, IUIAutomationTreeWalker *walker, IUIAutomationCacheRequest *cache, HWND hwnd, const QPoint &point, const QRect &windowBounds)
{
	QElapsedTimer timer;
	timer.start();

	QRect best;
	IUIAutomationElement *current = nullptr;
	if (FAILED(automation->ElementFromHandleBuildCache(hwnd, cache, &current)) || current == nullptr) {
		return best;
	}

	for (int depth = 0; depth < MaxDepth; ++depth) {
		IUIAutomationElement *chosen = nullptr;
		QRect chosenRect;

		IUIAutomationElement *child = nullptr;
		walker->GetFirstChildElementBuildCache(current, cache, &child);

		while (child != nullptr) {
			if (timer.elapsed() > UiaBudgetMs) {
				safeRelease(child);
				break;
			}

			BOOL offscreen = FALSE;
			RECT bounds{};
			child->get_CachedIsOffscreen(&offscreen);
			if (!offscreen && SUCCEEDED(child->get_CachedBoundingRectangle(&bounds))) {
				auto rect = toQRect(bounds);
				if (rect.width() > 0 && rect.height() > 0 && rect.contains(point)) {
					if (chosen == nullptr || rect.width() * rect.height() <= chosenRect.width() * chosenRect.height()) {
						safeRelease(chosen);
						chosen = child;
						chosen->AddRef();
						chosenRect = rect;
					}
				}
			}

			IUIAutomationElement *next = nullptr;
			walker->GetNextSiblingElementBuildCache(child, cache, &next);
			safeRelease(child);
			child = next;
		}

		safeRelease(current);

		if (chosen == nullptr) {
			break;
		}

		// Ignore tiny boxes like single characters, keep the last reasonably sized one
		if (chosenRect.width() >= MinimumBoxSize && chosenRect.height() >= MinimumBoxSize) {
			best = chosenRect;
		}

		current = chosen;

		if (timer.elapsed() > UiaBudgetMs) {
			break;
		}
	}

	safeRelease(current);

	return best.intersected(windowBounds);
}

} // namespace

WinSnapDetector::WinSnapDetector(QObject *parent) :
	QThread(parent),
	mHasPending(false),
	mStop(false)
{
}

WinSnapDetector::~WinSnapDetector()
{
	{
		QMutexLocker locker(&mMutex);
		mStop = true;
	}
	mCondition.wakeAll();
	wait();
}

void WinSnapDetector::request(const QPoint &physicalPos)
{
	{
		QMutexLocker locker(&mMutex);
		mPendingPos = physicalPos;
		mHasPending = true;
	}
	mCondition.wakeOne();
}

void WinSnapDetector::run()
{
	auto comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

	IUIAutomation *automation = nullptr;
	IUIAutomationTreeWalker *walker = nullptr;
	IUIAutomationCacheRequest *cache = nullptr;

	// If accessibility is not available we still snap to whole windows
	if (SUCCEEDED(CoCreateInstance(__uuidof(CUIAutomation), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation), reinterpret_cast<void **>(&automation))) && automation != nullptr) {
		automation->get_ControlViewWalker(&walker);
		automation->CreateCacheRequest(&cache);
		if (cache != nullptr) {
			cache->AddProperty(UIA_BoundingRectanglePropertyId);
			cache->AddProperty(UIA_IsOffscreenPropertyId);
			cache->put_TreeScope(TreeScope_Element);
		}
	}

	while (true) {
		QPoint pos;
		{
			QMutexLocker locker(&mMutex);
			while (!mHasPending && !mStop) {
				mCondition.wait(&mMutex);
			}
			if (mStop) {
				break;
			}
			pos = mPendingPos;
			mHasPending = false;
		}

		QRect result;
		POINT point{pos.x(), pos.y()};
		auto hwnd = findTopLevelWindow(point);
		if (hwnd != nullptr) {
			result = windowRect(hwnd);
			if (automation != nullptr && walker != nullptr && cache != nullptr) {
				auto inner = findInnerBox(automation, walker, cache, hwnd, pos, result);
				if (!inner.isEmpty()) {
					result = inner;
				}
			}
		}

		emit detected(pos, result);
	}

	safeRelease(cache);
	safeRelease(walker);
	safeRelease(automation);

	if (SUCCEEDED(comResult)) {
		CoUninitialize();
	}
}
