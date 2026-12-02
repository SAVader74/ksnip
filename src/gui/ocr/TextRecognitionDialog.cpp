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

#include "TextRecognitionDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

TextRecognitionDialog::TextRecognitionDialog(QWidget *parent) :
	QDialog(parent),
	mStatus(new QLabel(this)),
	mText(new QPlainTextEdit(this)),
	mCopyButton(new QPushButton(tr("Copy again"), this))
{
	setWindowTitle(tr("Text from image"));
	setWindowFlag(Qt::WindowContextHelpButtonHint, false);
	setAttribute(Qt::WA_DeleteOnClose);
	resize(520, 380);

	mStatus->setText(tr("Reading text..."));
	mStatus->setWordWrap(true);
	mText->setPlaceholderText(tr("The text found in the image appears here. You can edit it before copying."));
	mCopyButton->setEnabled(false);

	auto closeButton = new QPushButton(tr("Close"), this);
	connect(closeButton, &QPushButton::clicked, this, &QDialog::close);
	connect(mCopyButton, &QPushButton::clicked, this, [this]() {
		QApplication::clipboard()->setText(mText->toPlainText());
		mStatus->setText(tr("Copied to the clipboard."));
	});

	auto buttons = new QHBoxLayout;
	buttons->addStretch();
	buttons->addWidget(mCopyButton);
	buttons->addWidget(closeButton);

	auto layout = new QVBoxLayout(this);
	layout->addWidget(mStatus);
	layout->addWidget(mText);
	layout->addLayout(buttons);
}

void TextRecognitionDialog::showResult(const QString &text, const QString &language, const QString &error)
{
	if (!error.isEmpty()) {
		mStatus->setText(error);
		return;
	}

	mText->setPlainText(text);
	if (text.trimmed().isEmpty()) {
		mStatus->setText(tr("No text was found in the image (reading in %1).").arg(language));
		return;
	}

	QApplication::clipboard()->setText(text);
	mCopyButton->setEnabled(true);
	mStatus->setText(tr("Copied %1 characters to the clipboard (language: %2).").arg(text.size()).arg(language));
}
