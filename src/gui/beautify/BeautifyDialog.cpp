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

#include "BeautifyDialog.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFileDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSlider>
#include <QToolButton>
#include <QVBoxLayout>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
QImage currentWallpaper()
{
#ifdef _WIN32
	wchar_t path[MAX_PATH] = {};
	if (SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, path, 0) && path[0] != 0) {
		return QImage(QString::fromWCharArray(path));
	}
#endif
	return QImage();
}
}

namespace {
const QString Group = QStringLiteral("Beautify");
const int SwatchSize = 34;
const int SwatchColumns = 7;

QIcon swatchIcon(const BeautifyPreset &preset, const QImage &picture)
{
	QPixmap pixmap(SwatchSize * 2, SwatchSize * 2);
	pixmap.fill(Qt::transparent);
	QPainter painter(&pixmap);
	painter.setRenderHint(QPainter::Antialiasing);
	QPainterPath path;
	path.addRoundedRect(QRectF(2, 2, SwatchSize * 2 - 4, SwatchSize * 2 - 4), 14, 14);
	painter.setClipPath(path);

	if ((preset.kind == 4 || preset.kind == 5) && !picture.isNull()) {
		auto cover = picture.scaled(pixmap.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
		if (preset.kind == 5) { cover = cover.scaled(6, 6, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).scaled(pixmap.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation); }
		painter.drawImage(0, 0, cover);
	} else if ((preset.kind >= 4 && preset.kind <= 6)) {
		painter.fillRect(pixmap.rect(), QColor(0x3a, 0x3f, 0x4b));
		painter.setPen(QPen(QColor(255, 255, 255, 230), 6, Qt::SolidLine, Qt::RoundCap));
		painter.drawLine(SwatchSize - 12, SwatchSize, SwatchSize + 12, SwatchSize);
		painter.drawLine(SwatchSize, SwatchSize - 12, SwatchSize, SwatchSize + 12);
	} else if (preset.kind == 1) {
		// Checkerboard means transparent
		for (int y = 0; y < 4; ++y) {
			for (int x = 0; x < 4; ++x) {
				painter.fillRect(2 + x * 16, 2 + y * 16, 16, 16, ((x + y) % 2) ? QColor(0xc9, 0xcc, 0xd4) : QColor(0xf3, 0xf4, 0xf7));
			}
		}
	} else if (preset.kind >= 2 && preset.kind <= 3) {
		QLinearGradient gradient(0, 0, SwatchSize * 2, SwatchSize * 2);
		gradient.setColorAt(0, QColor(0xe9, 0x8f, 0x5b));
		gradient.setColorAt(0.5, QColor(0x8f, 0x7b, 0xd9));
		gradient.setColorAt(1, QColor(0x4f, 0xa8, 0xc9));
		painter.fillRect(pixmap.rect(), gradient);
		if (preset.kind == 3) { painter.fillRect(pixmap.rect(), QColor(0, 0, 0, 130)); }
		painter.setPen(QPen(QColor(255, 255, 255, 220), 5, Qt::SolidLine, Qt::RoundCap));
		painter.drawEllipse(QPointF(SwatchSize, SwatchSize), 11, 11);
	} else {
		QLinearGradient gradient(0, 0, SwatchSize * 2, SwatchSize * 2);
		gradient.setColorAt(0, preset.from);
		gradient.setColorAt(1, preset.to);
		painter.fillRect(pixmap.rect(), gradient);
	}
	painter.end();
	return QIcon(pixmap);
}
}

BeautifyDialog::BeautifyDialog(const QImage &image, QWidget *parent) :
	QDialog(parent),
	mImage(image),
	mSwatches(new QButtonGroup(this)),
	mRatioCombo(new QComboBox(this)),
	mPaddingSlider(new QSlider(Qt::Horizontal, this)),
	mRadiusSlider(new QSlider(Qt::Horizontal, this)),
	mShadowSlider(new QSlider(Qt::Horizontal, this)),
	mInsetSlider(new QSlider(Qt::Horizontal, this)),
	mBalanceCheck(new QCheckBox(tr("Frame matches the picture edges"), this)),
	mWallpaper(currentWallpaper()),
	mLastPreset(0),
	mPreview(new QLabel(this))
{
	setWindowTitle(tr("Beautify"));
	setWindowFlag(Qt::WindowContextHelpButtonHint, false);
	setMinimumSize(900, 680);
	resize(1020, 720);

	mPaddingSlider->setRange(0, 240);
	mRadiusSlider->setRange(0, 60);
	mShadowSlider->setRange(0, 80);
	mInsetSlider->setRange(0, 80);

	BeautifyOptions defaults;
	QSettings settings;
	settings.beginGroup(Group);
	auto savedPreset = settings.value(QStringLiteral("Preset2"), defaults.preset).toInt();
	mPaddingSlider->setValue(settings.value(QStringLiteral("Padding"), defaults.padding).toInt());
	mRadiusSlider->setValue(settings.value(QStringLiteral("Radius"), defaults.cornerRadius).toInt());
	mShadowSlider->setValue(settings.value(QStringLiteral("Shadow"), defaults.shadow).toInt());
	mInsetSlider->setValue(settings.value(QStringLiteral("Inset"), 0).toInt());
	mBalanceCheck->setChecked(settings.value(QStringLiteral("Balance"), false).toBool());
	auto savedRatio = settings.value(QStringLiteral("Ratio"), 0).toInt();
	settings.endGroup();

	mPreview->setAlignment(Qt::AlignCenter);
	mPreview->setMinimumSize(520, 420);
	mPreview->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	mPreview->setStyleSheet(QStringLiteral("QLabel { border: 1px solid palette(mid); border-radius: 12px; background: palette(base); }"));

	// Panel on the right: backgrounds first, in three groups like the popular Mac apps
	auto title = [this](const QString &text) {
		auto label = new QLabel(text, this);
		label->setStyleSheet(QStringLiteral("QLabel { font-weight: 600; }"));
		return label;
	};

	QGridLayout *grids[3];
	int counts[3] = { 0, 0, 0 };
	for (auto &g : grids) { g = new QGridLayout; g->setSpacing(8); }
	auto presets = ImageBeautifier::presets();
	for (int i = 0; i < presets.size(); ++i) {
		auto button = new QToolButton(this);
		button->setCheckable(true);
		button->setIcon(swatchIcon(presets.at(i), mWallpaper));
		button->setIconSize(QSize(SwatchSize, SwatchSize));
		button->setToolTip(presets.at(i).name);
		button->setProperty("swatch", true);
		button->setFixedSize(SwatchSize + 8, SwatchSize + 8);
		button->setStyleSheet(QStringLiteral("QToolButton { border: 2px solid transparent; border-radius: 12px; padding: 0px; } "
											 "QToolButton:hover { border-color: palette(mid); } "
											 "QToolButton:checked { border-color: palette(highlight); }"));
		mSwatches->addButton(button, i);
		auto kind = presets.at(i).kind;
		auto group = kind == 0 ? 0 : (kind == 7 ? 2 : 1);
		grids[group]->addWidget(button, counts[group] / SwatchColumns, counts[group] % SwatchColumns);
		++counts[group];
	}
	// A saved "own picture" choice cannot be restored, the picture is gone
	if (presets.value(savedPreset).kind == 6) { savedPreset = 0; }
	if (auto saved = mSwatches->button(qBound(0, savedPreset, presets.size() - 1))) { saved->setChecked(true); }
	mLastPreset = qMax(0, mSwatches->checkedId());

	mRatioCombo->addItems(ImageBeautifier::ratioNames());
	mRatioCombo->setCurrentIndex(qBound(0, savedRatio, mRatioCombo->count() - 1));

	auto panel = new QVBoxLayout;
	panel->setSpacing(10);
	panel->addWidget(title(tr("Gradients")));
	panel->addLayout(grids[0]);
	panel->addWidget(title(tr("Wallpaper, blur and picture")));
	panel->addLayout(grids[1]);
	panel->addWidget(title(tr("Plain colour")));
	panel->addLayout(grids[2]);
	panel->addSpacing(8);
	panel->addWidget(title(tr("Shape")));
	panel->addWidget(mRatioCombo);
	panel->addSpacing(8);
	panel->addWidget(createSlider(tr("Padding"), mPaddingSlider, 240));
	panel->addWidget(createSlider(tr("Corner radius"), mRadiusSlider, 60));
	panel->addWidget(createSlider(tr("Shadow"), mShadowSlider, 80));
	panel->addWidget(createSlider(tr("Frame (inset)"), mInsetSlider, 80));
	panel->addWidget(mBalanceCheck);
	panel->addStretch();

	auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	buttons->button(QDialogButtonBox::Ok)->setText(tr("Apply"));
	buttons->button(QDialogButtonBox::Ok)->setDefault(true);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(this, &QDialog::accepted, this, [this]() { saveOptions(); });

	auto content = new QWidget;
	content->setLayout(panel);
	panel->setContentsMargins(4, 0, 12, 0);
	auto scroll = new QScrollArea(this);
	scroll->setWidget(content);
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scroll->viewport()->setAutoFillBackground(false);
	content->setAutoFillBackground(false);

	auto side = new QWidget(this);
	side->setFixedWidth(SwatchColumns * (SwatchSize + 8) + (SwatchColumns - 1) * 8 + 40);
	auto sideLayout = new QVBoxLayout(side);
	sideLayout->setContentsMargins(0, 0, 0, 0);
	sideLayout->setSpacing(10);
	sideLayout->addWidget(scroll, 1);
	sideLayout->addWidget(buttons);

	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(16, 16, 16, 16);
	layout->setSpacing(18);
	layout->addWidget(mPreview, 1);
	layout->addWidget(side);

	connect(mSwatches, QOverload<int>::of(&QButtonGroup::buttonClicked), this, &BeautifyDialog::presetClicked);
	connect(mBalanceCheck, &QCheckBox::toggled, this, [this]() { updatePreview(); });
	connect(mRatioCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { updatePreview(); });
	for (auto slider : { mPaddingSlider, mRadiusSlider, mShadowSlider, mInsetSlider }) {
		connect(slider, &QSlider::valueChanged, this, [this]() { updatePreview(); });
	}

	updatePreview();
}

QWidget *BeautifyDialog::createSlider(const QString &title, QSlider *slider, int maximum)
{
	slider->setRange(0, maximum);
	auto value = new QLabel(QString::number(slider->value()), this);
	value->setMinimumWidth(34);
	value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	connect(slider, &QSlider::valueChanged, value, [value](int v) { value->setText(QString::number(v)); });

	auto label = new QLabel(title, this);
	label->setStyleSheet(QStringLiteral("QLabel { font-weight: 600; }"));

	auto row = new QHBoxLayout;
	row->addWidget(slider, 1);
	row->addWidget(value);

	auto box = new QWidget(this);
	auto column = new QVBoxLayout(box);
	column->setContentsMargins(0, 0, 0, 0);
	column->setSpacing(4);
	column->addWidget(label);
	column->addLayout(row);
	return box;
}

QImage BeautifyDialog::result() const
{
	return ImageBeautifier::apply(mImage, options());
}

BeautifyOptions BeautifyDialog::options() const
{
	BeautifyOptions o;
	o.preset = qMax(0, mSwatches->checkedId());
	o.padding = mPaddingSlider->value();
	o.cornerRadius = mRadiusSlider->value();
	o.shadow = mShadowSlider->value();
	o.ratio = mRatioCombo->currentIndex();
	o.inset = mInsetSlider->value();
	o.autoBalance = mBalanceCheck->isChecked();
	auto kind = ImageBeautifier::presets().value(o.preset).kind;
	o.background = kind == 6 ? mOwnPicture : mWallpaper;
	return o;
}

void BeautifyDialog::resizeEvent(QResizeEvent *event)
{
	QDialog::resizeEvent(event);
	updatePreview();
}

void BeautifyDialog::updatePreview()
{
	auto dpr = devicePixelRatioF();
	auto full = ImageBeautifier::apply(mImage, options());
	auto target = mPreview->size() - QSize(24, 24);
	auto scaled = full.scaled(target * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	scaled.setDevicePixelRatio(dpr);
	mPreview->setPixmap(QPixmap::fromImage(scaled));
}

void BeautifyDialog::presetClicked(int id)
{
	auto kind = ImageBeautifier::presets().value(id).kind;
	if (kind == 6) {
		auto path = QFileDialog::getOpenFileName(this, tr("Choose a background picture"), QString(), tr("Pictures (*.png *.jpg *.jpeg *.bmp *.webp)"));
		QImage picture(path);
		if (picture.isNull()) {
			// Nothing chosen, go back to the previous background
			if (auto previous = mSwatches->button(mLastPreset)) { previous->setChecked(true); }
			return;
		}
		mOwnPicture = picture;
	}
	mLastPreset = id;
	updatePreview();
}

void BeautifyDialog::saveOptions() const
{
	auto o = options();
	QSettings settings;
	settings.beginGroup(Group);
	settings.setValue(QStringLiteral("Preset2"), o.preset);
	settings.setValue(QStringLiteral("Padding"), o.padding);
	settings.setValue(QStringLiteral("Radius"), o.cornerRadius);
	settings.setValue(QStringLiteral("Shadow"), o.shadow);
	settings.setValue(QStringLiteral("Ratio"), o.ratio);
	settings.setValue(QStringLiteral("Inset"), o.inset);
	settings.setValue(QStringLiteral("Balance"), o.autoBalance);
	settings.endGroup();
}
