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

#include "WinScrollCapture.h"

#include <QElapsedTimer>
#include <QHash>
#include <QPainter>
#include <QVector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace {

const int ScrollbarMargin = 24;      // right edge is ignored when comparing rows (scrollbars move)
const int MaxResultHeight = 30000;
const int MaxSteps = 400;

QImage grabRect(const QRect &rect)
{
	auto screen = GetDC(nullptr);
	auto memory = CreateCompatibleDC(screen);

	BITMAPINFO info{};
	info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	info.bmiHeader.biWidth = rect.width();
	info.bmiHeader.biHeight = -rect.height();   // top-down
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	info.bmiHeader.biCompression = BI_RGB;

	void *bits = nullptr;
	auto bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
	auto old = SelectObject(memory, bitmap);
	BitBlt(memory, 0, 0, rect.width(), rect.height(), screen, rect.x(), rect.y(), SRCCOPY | CAPTUREBLT);

	QImage image(rect.size(), QImage::Format_RGB32);
	for (int y = 0; y < rect.height(); ++y) {
		memcpy(image.scanLine(y), static_cast<const uchar *>(bits) + static_cast<size_t>(y) * rect.width() * 4, static_cast<size_t>(rect.width()) * 4);
	}

	SelectObject(memory, old);
	DeleteObject(bitmap);
	DeleteDC(memory);
	ReleaseDC(nullptr, screen);
	return image;
}

struct RowInfo
{
	QVector<quint64> hash;
	QVector<bool> blank;
};

RowInfo computeRows(const QImage &image)
{
	RowInfo info;
	auto width = image.width() > 200 ? image.width() - ScrollbarMargin : image.width();
	info.hash.resize(image.height());
	info.blank.resize(image.height());
	for (int y = 0; y < image.height(); ++y) {
		auto line = reinterpret_cast<const quint32 *>(image.constScanLine(y));
		quint64 hash = 1469598103934665603ULL;
		bool blank = true;
		for (int x = 0; x < width; ++x) {
			auto pixel = line[x] & 0x00F8F8F8;   // ignore the lowest bits, tiny rendering noise
			if (pixel != (line[0] & 0x00F8F8F8)) { blank = false; }
			hash = (hash ^ pixel) * 1099511628211ULL;
		}
		info.hash[y] = hash;
		info.blank[y] = blank;
	}
	return info;
}

bool sameRows(const RowInfo &a, const RowInfo &b)
{
	return a.hash == b.hash;
}

// How many pixels did the content move up between the two pictures? 0 when it could not be worked out.
int findShift(const RowInfo &previous, const RowInfo &current, int top, int bottom)
{
	QHash<quint64, QVector<int>> rows;
	for (int y = top; y < bottom; ++y) {
		if (!previous.blank[y]) { rows[previous.hash[y]].append(y); }
	}

	QHash<int, int> votes;
	int nonBlank = 0;
	for (int y = top; y < bottom; ++y) {
		if (current.blank[y]) { continue; }
		++nonBlank;
		auto it = rows.constFind(current.hash[y]);
		if (it == rows.constEnd() || it->size() > 12) { continue; }   // very repetitive rows tell us nothing
		for (auto previousY : *it) {
			auto shift = previousY - y;
			if (shift > 0) { ++votes[shift]; }
		}
	}

	int bestShift = 0;
	int bestVotes = 0;
	for (auto it = votes.constBegin(); it != votes.constEnd(); ++it) {
		if (it.value() > bestVotes) { bestVotes = it.value(); bestShift = it.key(); }
	}

	// Rows that could overlap for this shift must mostly agree
	auto overlapRows = (bottom - top) - bestShift;
	if (bestShift <= 0 || overlapRows <= 0 || bestVotes < 6 || bestVotes * 4 < qMin(nonBlank, overlapRows)) {
		return 0;
	}
	return bestShift;
}

void sendWheel(int notches)
{
	for (int i = 0; i < qAbs(notches); ++i) {
		INPUT input{};
		input.type = INPUT_MOUSE;
		input.mi.dwFlags = MOUSEEVENTF_WHEEL;
		input.mi.mouseData = static_cast<DWORD>(notches < 0 ? WHEEL_DELTA : -WHEEL_DELTA);   // positive notches = scroll down
		SendInput(1, &input, sizeof(INPUT));
		Sleep(12);
	}
}

// Waits until the picture stops changing, pages often scroll with an animation
QImage grabStable(const QRect &region)
{
	Sleep(180);
	auto image = grabRect(region);
	auto rows = computeRows(image);
	for (int i = 0; i < 16; ++i) {
		Sleep(70);
		auto next = grabRect(region);
		auto nextRows = computeRows(next);
		if (sameRows(rows, nextRows)) { return next; }
		image = next;
		rows = nextRows;
	}
	return image;
}

bool stopRequested()
{
	return (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
}

// Finds where the first picture is on the screen
bool locate(const QImage &first, const QRect &virtualScreen, QRect &region)
{
	auto desktop = grabRect(virtualScreen);

	// Rows of the picture with the most variety make good fingerprints
	QVector<QPair<int, int>> candidates;
	for (int y = 0; y < first.height(); y += 3) {
		auto line = reinterpret_cast<const quint32 *>(first.constScanLine(y));
		int changes = 0;
		for (int x = 1; x < qMin(first.width(), 160); ++x) {
			if (line[x] != line[x - 1]) { ++changes; }
		}
		candidates.append({ changes, y });
	}
	std::sort(candidates.begin(), candidates.end(), [](const QPair<int, int> &a, const QPair<int, int> &b) { return a.first > b.first; });
	if (candidates.isEmpty() || candidates.first().first < 4) { return false; }

	QVector<int> rows;
	for (int i = 0; i < candidates.size() && rows.size() < 6; ++i) {
		rows.append(candidates[i].second);
	}

	auto segment = qMin(first.width(), 64);
	auto referenceRow = rows.first();
	auto reference = reinterpret_cast<const quint32 *>(first.constScanLine(referenceRow));

	for (int y = 0; y + first.height() <= desktop.height(); ++y) {
		auto line = reinterpret_cast<const quint32 *>(desktop.constScanLine(y + referenceRow));
		for (int x = 0; x + first.width() <= desktop.width(); ++x) {
			bool match = true;
			for (int i = 0; i < segment; ++i) {
				if (((line[x + i] ^ reference[i]) & 0x00F8F8F8) != 0) { match = false; break; }
			}
			if (!match) { continue; }

			// Check the other fingerprint rows over their full width
			int good = 0;
			for (auto row : rows) {
				auto a = reinterpret_cast<const quint32 *>(first.constScanLine(row));
				auto b = reinterpret_cast<const quint32 *>(desktop.constScanLine(y + row)) + x;
				int same = 0;
				for (int i = 0; i < first.width(); ++i) {
					if (((a[i] ^ b[i]) & 0x00F8F8F8) == 0) { ++same; }
				}
				if (same * 10 >= first.width() * 9) { ++good; }
			}
			if (good >= rows.size() - 1) {
				region = QRect(virtualScreen.x() + x, virtualScreen.y() + y, first.width(), first.height());
				return true;
			}
		}
	}
	return false;
}

} // namespace

WinScrollCapture::WinScrollCapture(const QImage &firstFrame, QObject *parent) :
	QThread(parent),
	mFirstFrame(firstFrame.convertToFormat(QImage::Format_RGB32))
{
}

void WinScrollCapture::run()
{
	// Give the selection overlay and the ksnip window time to disappear completely
	Sleep(700);

	QRect virtualScreen(GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN));
	QRect region;
	if (!locate(mFirstFrame, virtualScreen, region)) {
		emit finished(mFirstFrame, tr("Could not find the selected area on the screen again, so only a normal capture was made. "
									  "Make sure nothing moves over the area while it is being captured."));
		return;
	}

	SetCursorPos(region.center().x(), region.center().y());
	Sleep(150);

	auto first = grabRect(region);
	auto previous = first;
	auto previousRows = computeRows(previous);
	const int height = first.height();

	int top = 0;
	int bottom = 0;
	int notches = qMax(1, qRound(height * 0.35 / 100.0));
	int stepCount = 0;
	int totalHeight = height;
	int stalled = 0;
	QString message;
	QVector<QImage> strips;
	QImage last = first;

	while (stepCount < MaxSteps) {
		if (stopRequested()) { message = tr("Stopped with Esc."); break; }

		sendWheel(notches);
		auto current = grabStable(region);
		auto currentRows = computeRows(current);

		if (sameRows(previousRows, currentRows)) {
			if (++stalled >= 2 || stepCount > 0) { break; }   // reached the end, or the area does not scroll
			continue;
		}
		stalled = 0;

		if (stepCount == 0) {
			// Whatever did not move between the first two pictures is a fixed header or footer
			auto limit = static_cast<int>(height * 0.35);
			while (top < limit && previousRows.hash[top] == currentRows.hash[top]) { ++top; }
			while (bottom < limit && previousRows.hash[height - 1 - bottom] == currentRows.hash[height - 1 - bottom]) { ++bottom; }
		}

		auto shift = findShift(previousRows, currentRows, top, height - bottom);
		if (shift <= 0) {
			message = tr("Stopped because the pictures could not be lined up, the result may be shorter than the page.");
			break;
		}

		strips.append(current.copy(0, height - bottom - shift, current.width(), shift));
		totalHeight += shift;
		last = current;
		previous = current;
		previousRows = currentRows;
		++stepCount;

		if (stepCount == 1) {
			// Aim for roughly 60 percent of the visible area per step so there is plenty of overlap
			auto perNotch = static_cast<double>(shift) / qMax(1, notches);
			notches = qBound(1, qRound((height - top - bottom) * 0.6 / qMax(1.0, perNotch)), 20);
		}

		if (totalHeight > MaxResultHeight) {
			message = tr("Stopped at the maximum length of %1 pixels.").arg(MaxResultHeight);
			break;
		}
	}

	if (stepCount == 0 && message.isEmpty()) {
		message = tr("The selected area did not scroll. Select the part of the page that scrolls, for example the document or message list.");
	}

	// Put the pieces together
	QImage result(first.width(), totalHeight, QImage::Format_RGB32);
	result.fill(Qt::white);
	QPainter painter(&result);
	painter.drawImage(0, 0, first.copy(0, 0, first.width(), height - bottom));
	int y = height - bottom;
	for (auto const &strip : strips) {
		painter.drawImage(0, y, strip);
		y += strip.height();
	}
	if (bottom > 0) {
		painter.drawImage(0, y, last.copy(0, height - bottom, last.width(), bottom));
	}
	painter.end();

	// The footer sits at the end of the image when there is one
	if (bottom > 0) {
		result = result.copy(0, 0, first.width(), y + bottom);
	}

	emit finished(result, message);
}
