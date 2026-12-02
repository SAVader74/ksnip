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

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

namespace {
const QSize PreviewSize(520, 380);
const QString Group = QStringLiteral("Beautify");
}

BeautifyDialog::BeautifyDialog(const QImage &image, QWidget *parent) :
	QDialog(parent),
	mImage(image),
	mPresetCombo(new QComboBox(this)),
	mPaddingSlider(new QSlider(Qt::Horizontal, this)),
	mRadiusSlider(new QSlider(Qt::Horizontal, this)),
	mShadowSlider(new QSlider(Qt::Horizontal, this)),
	mPreview(new QLabel(this))
{
	setWindowTitle(tr("Beautify"));

	for (const auto &preset : ImageBeautifier::presets()) {
		mPresetCombo->addItem(preset.name);
	}
	mPaddingSlider->setRange(0, 200);
	mRadiusSlider->setRange(0, 48);
	mShadowSlider->setRange(0, 60);

	BeautifyOptions defaults;
	QSettings settings;
	settings.beginGroup(Group);
	mPresetCombo->setCurrentIndex(settings.value(QStringLiteral("Preset"), defaults.preset).toInt());
	mPaddingSlider->setValue(settings.value(QStringLiteral("Padding"), defaults.padding).toInt());
	mRadiusSlider->setValue(settings.value(QStringLiteral("Radius"), defaults.cornerRadius).toInt());
	mShadowSlider->setValue(settings.value(QStringLiteral("Shadow"), defaults.shadow).toInt());
	settings.endGroup();

	mPreview->setFixedSize(PreviewSize);
	mPreview->setAlignment(Qt::AlignCenter);
	mPreview->setStyleSheet(QStringLiteral("QLabel { border: 1px solid palette(mid); border-radius: 8px; }"));

	auto form = new QFormLayout;
	form->addRow(tr("Background"), mPresetCombo);
	form->addRow(tr("Padding"), mPaddingSlider);
	form->addRow(tr("Corner radius"), mRadiusSlider);
	form->addRow(tr("Shadow"), mShadowSlider);

	auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	buttons->button(QDialogButtonBox::Ok)->setText(tr("Apply"));
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(this, &QDialog::accepted, this, [this]() { saveOptions(); });

	auto layout = new QVBoxLayout(this);
	layout->addWidget(mPreview);
	layout->addLayout(form);
	layout->addWidget(buttons);

	connect(mPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { updatePreview(); });
	for (auto slider : { mPaddingSlider, mRadiusSlider, mShadowSlider }) {
		connect(slider, &QSlider::valueChanged, this, [this]() { updatePreview(); });
	}

	updatePreview();
}

QImage BeautifyDialog::result() const
{
	return ImageBeautifier::apply(mImage, options());
}

BeautifyOptions BeautifyDialog::options() const
{
	BeautifyOptions o;
	o.preset = mPresetCombo->currentIndex();
	o.padding = mPaddingSlider->value();
	o.cornerRadius = mRadiusSlider->value();
	o.shadow = mShadowSlider->value();
	return o;
}

void BeautifyDialog::updatePreview()
{
	auto dpr = devicePixelRatioF();
	auto full = ImageBeautifier::apply(mImage, options());
	auto scaled = full.scaled(PreviewSize * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
	scaled.setDevicePixelRatio(dpr);
	mPreview->setPixmap(QPixmap::fromImage(scaled));
}

void BeautifyDialog::saveOptions() const
{
	auto o = options();
	QSettings settings;
	settings.beginGroup(Group);
	settings.setValue(QStringLiteral("Preset"), o.preset);
	settings.setValue(QStringLiteral("Padding"), o.padding);
	settings.setValue(QStringLiteral("Radius"), o.cornerRadius);
	settings.setValue(QStringLiteral("Shadow"), o.shadow);
	settings.endGroup();
}
