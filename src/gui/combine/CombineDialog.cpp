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


#include "CombineDialog.h"

#include <QLabel>
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QPainter>
#include <QtMath>
#include <QVector>
#include <algorithm>

CombineDialog::CombineDialog(const QImage &current, QWidget *parent) :
	QDialog(parent),
	mPreview(new QLabel(this)),
	mList(new QListWidget(this)),
	mLayoutCombo(new QComboBox(this)),
	mBackgroundCombo(new QComboBox(this)),
	mGapSpin(new QSpinBox(this)),
	mSameSizeCheck(new QCheckBox(tr("Make them the same size"), this)),
	mOkButton(new QPushButton(tr("Combine"), this))
{
	setWindowTitle(tr("Combine Screenshots"));
	resize(900, 640);

	mPreview->setAlignment(Qt::AlignCenter);
	mPreview->setMinimumSize(400, 300);
	mPreview->setStyleSheet(QStringLiteral("background: #808080;"));
	mList->setMaximumWidth(260);
	mList->setToolTip(tr("The order here is the order in the combined picture."));

	mLayoutCombo->addItem(tr("Side by side"), SideBySide);
	mLayoutCombo->addItem(tr("One under the other"), Stacked);
	mLayoutCombo->addItem(tr("Grid"), Grid);
	mBackgroundCombo->addItem(tr("Transparent"));
	mBackgroundCombo->addItem(tr("White"));
	mBackgroundCombo->addItem(tr("Black"));
	mGapSpin->setRange(0, 200);
	mGapSpin->setValue(10);
	mGapSpin->setSuffix(tr(" px"));
	mSameSizeCheck->setChecked(true);
	mSameSizeCheck->setToolTip(tr("Shrinks or enlarges the pictures so they line up neatly. Untick to keep each at its own size."));

	auto addButton = new QPushButton(tr("Add pictures..."), this);
	auto upButton = new QPushButton(tr("Move up"), this);
	auto downButton = new QPushButton(tr("Move down"), this);
	auto removeButton = new QPushButton(tr("Remove"), this);
	auto cancelButton = new QPushButton(tr("Cancel"), this);

	auto form = new QFormLayout;
	form->addRow(tr("Join:"), mLayoutCombo);
	form->addRow(tr("Gap:"), mGapSpin);
	form->addRow(tr("Background:"), mBackgroundCombo);

	auto left = new QVBoxLayout;
	left->addWidget(new QLabel(tr("Pictures to combine:"), this));
	left->addWidget(mList, 1);
	left->addWidget(addButton);
	auto moveRow = new QHBoxLayout;
	moveRow->addWidget(upButton);
	moveRow->addWidget(downButton);
	left->addLayout(moveRow);
	left->addWidget(removeButton);
	left->addLayout(form);
	left->addWidget(mSameSizeCheck);

	auto top = new QHBoxLayout;
	top->addLayout(left);
	top->addWidget(mPreview, 1);

	auto buttons = new QHBoxLayout;
	buttons->addStretch(1);
	buttons->addWidget(mOkButton);
	buttons->addWidget(cancelButton);

	auto layout = new QVBoxLayout(this);
	layout->addLayout(top, 1);
	layout->addLayout(buttons);

	connect(addButton, &QPushButton::clicked, this, &CombineDialog::addFiles);
	connect(upButton, &QPushButton::clicked, this, [this] { moveSelected(-1); });
	connect(downButton, &QPushButton::clicked, this, [this] { moveSelected(1); });
	connect(removeButton, &QPushButton::clicked, this, &CombineDialog::removeSelected);
	connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
	connect(mOkButton, &QPushButton::clicked, this, &QDialog::accept);
	connect(mLayoutCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CombineDialog::refresh);
	connect(mBackgroundCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &CombineDialog::refresh);
	connect(mGapSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &CombineDialog::refresh);
	connect(mSameSizeCheck, &QCheckBox::toggled, this, &CombineDialog::refresh);

	if (!current.isNull()) {
		addImage(current, tr("Current picture"));
	}
	refresh();
}

QImage CombineDialog::result() const
{
	return mResult;
}

QColor CombineDialog::background() const
{
	switch (mBackgroundCombo->currentIndex()) {
		case 1: return Qt::white;
		case 2: return Qt::black;
		default: return QColor(0, 0, 0, 0);
	}
}

void CombineDialog::addFiles()
{
	auto files = QFileDialog::getOpenFileNames(this, tr("Add pictures"), QString(), tr("Pictures (*.png *.jpg *.jpeg *.bmp *.gif *.webp)"));
	for (const auto &file : files) {
		QImage image(file);
		if (!image.isNull()) {
			addImage(image, QFileInfo(file).fileName());
		}
	}
	refresh();
}

void CombineDialog::addImage(const QImage &image, const QString &name)
{
	mImages.append(image.convertToFormat(QImage::Format_ARGB32));
	mList->addItem(name);
}

void CombineDialog::moveSelected(int delta)
{
	auto row = mList->currentRow();
	auto target = row + delta;
	if (row < 0 || target < 0 || target >= mImages.size()) {
		return;
	}
	mImages.swapItemsAt(row, target);
	auto item = mList->takeItem(row);
	mList->insertItem(target, item);
	mList->setCurrentRow(target);
	refresh();
}

void CombineDialog::removeSelected()
{
	auto row = mList->currentRow();
	if (row < 0) {
		return;
	}
	mImages.removeAt(row);
	delete mList->takeItem(row);
	refresh();
}

void CombineDialog::refresh()
{
	mOkButton->setEnabled(mImages.size() >= 2);
	if (mImages.size() < 2) {
		mResult = QImage();
		mPreview->setPixmap(QPixmap());
		mPreview->setText(tr("Add at least two pictures to combine."));
		return;
	}

	mResult = combine(mImages, static_cast<Layout>(mLayoutCombo->currentData().toInt()), mGapSpin->value(), background(), mSameSizeCheck->isChecked());

	// Chequer board so transparent areas are visible
	QImage shown(mResult.size(), QImage::Format_ARGB32);
	QPainter painter(&shown);
	for (int y = 0; y < shown.height(); y += 16) {
		for (int x = 0; x < shown.width(); x += 16) {
			painter.fillRect(x, y, 16, 16, ((x / 16 + y / 16) % 2) ? QColor(200, 200, 200) : QColor(255, 255, 255));
		}
	}
	painter.drawImage(0, 0, mResult);
	painter.end();
	mPreview->setPixmap(QPixmap::fromImage(shown).scaled(mPreview->size() - QSize(8, 8), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

QImage CombineDialog::combine(const QList<QImage> &images, Layout layout, int gap, const QColor &background, bool sameSize)
{
	if (images.isEmpty()) {
		return {};
	}

	QList<QImage> items = images;
	if (sameSize) {
		// Side by side: same height. Stacked: same width. Grid: same width and height as the largest.
		int target = 0;
		for (const auto &image : items) {
			target = qMax(target, layout == SideBySide ? image.height() : image.width());
		}
		for (auto &image : items) {
			if (layout == SideBySide && image.height() != target) {
				image = image.scaledToHeight(target, Qt::SmoothTransformation);
			} else if (layout != SideBySide && image.width() != target) {
				image = image.scaledToWidth(target, Qt::SmoothTransformation);
			}
		}
	}

	// Work out where each picture goes
	QList<QPoint> positions;
	QSize total;
	if (layout == SideBySide) {
		int x = 0, h = 0;
		for (const auto &image : items) {
			positions.append(QPoint(x, 0));
			x += image.width() + gap;
			h = qMax(h, image.height());
		}
		total = QSize(x - gap, h);
	} else if (layout == Stacked) {
		int y = 0, w = 0;
		for (const auto &image : items) {
			positions.append(QPoint(0, y));
			y += image.height() + gap;
			w = qMax(w, image.width());
		}
		total = QSize(w, y - gap);
	} else {
		auto columns = static_cast<int>(qCeil(qSqrt(static_cast<double>(items.size()))));
		auto rows = (items.size() + columns - 1) / columns;
		QVector<int> colWidths(columns, 0), rowHeights(rows, 0);
		for (int i = 0; i < items.size(); ++i) {
			colWidths[i % columns] = qMax(colWidths[i % columns], items[i].width());
			rowHeights[i / columns] = qMax(rowHeights[i / columns], items[i].height());
		}
		int totalW = gap * (columns - 1), totalH = gap * (rows - 1);
		for (auto w : colWidths) totalW += w;
		for (auto h : rowHeights) totalH += h;
		for (int i = 0; i < items.size(); ++i) {
			int x = 0, y = 0;
			for (int c = 0; c < i % columns; ++c) x += colWidths[c] + gap;
			for (int r = 0; r < i / columns; ++r) y += rowHeights[r] + gap;
			positions.append(QPoint(x, y));
		}
		total = QSize(totalW, totalH);
	}

	QImage result(total, QImage::Format_ARGB32);
	result.fill(background);
	QPainter painter(&result);
	for (int i = 0; i < items.size(); ++i) {
		painter.drawImage(positions[i], items[i]);
	}
	return result;
}
