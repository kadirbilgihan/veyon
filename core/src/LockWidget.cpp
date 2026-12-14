// SPDX-FileCopyrightText: 2006-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QScreen>
#include <QWindow>

#include "LockWidget.h"
#include "PlatformCoreFunctions.h"
#include "PlatformInputDeviceFunctions.h"


LockWidget::LockWidget(Mode mode, const QPixmap& background, QWidget* parent) :
	QWidget(parent, Qt::X11BypassWindowManagerHint),
	m_background(background),
	m_mode(mode)
{
	auto leftMostScreen = QGuiApplication::primaryScreen();
	int minimumX = 0;
	const auto screens = QGuiApplication::screens();
	for (auto* screen : screens)
	{
		if (screen->geometry().x() < minimumX)
		{
			minimumX = screen->geometry().x();
			leftMostScreen = screen;
		}
	}

	if (mode == DesktopVisible)
	{
		m_background = leftMostScreen->grabWindow(0);
	}

	VeyonCore::platform().coreFunctions().setSystemUiState(false);
	VeyonCore::platform().inputDeviceFunctions().disableInputDevices();

	setWindowTitle({});

#ifdef Q_OS_LINUX
	show();
#endif
	move(leftMostScreen->geometry().topLeft());
#ifndef Q_OS_LINUX
	showFullScreen();
#endif
	windowHandle()->setScreen(leftMostScreen);
	setFixedSize(leftMostScreen->virtualSize());

	VeyonCore::platform().coreFunctions().raiseWindow(this, true);
#ifdef Q_OS_LINUX
	showFullScreen();
#endif

	setFocusPolicy(Qt::StrongFocus);
	setFocus();
	grabMouse();
	grabKeyboard();
	setCursor(Qt::BlankCursor);
	QGuiApplication::setOverrideCursor(Qt::BlankCursor);

	QCursor::setPos(mapToGlobal(QPoint(0, 0)));
}



LockWidget::~LockWidget()
{
	VeyonCore::platform().inputDeviceFunctions().enableInputDevices();
	VeyonCore::platform().coreFunctions().setSystemUiState(true);

	QGuiApplication::restoreOverrideCursor();
}



void LockWidget::paintEvent(QPaintEvent* event)
{
	Q_UNUSED(event);

	QPainter p(this);
	switch (m_mode)
	{
	case DesktopVisible:
		p.drawPixmap(0, 0, m_background);
		break;

	case BackgroundPixmap:
	{
		QLinearGradient grad(0, 0, width(), height());
		grad.setColorAt(0.0, QColor(15, 23, 52));
		grad.setColorAt(0.6, QColor(30, 41, 82));
		grad.setColorAt(1.0, QColor(127, 29, 29));
		p.fillRect(rect(), grad);

		QPixmap logo(QStringLiteral(":/core/icon128.png"));
		if (logo.isNull())
		{
			logo = m_background;
		}
		const int logoSize = 160;
		const int cy = height() / 2 - 40;
		if (!logo.isNull())
		{
			QPixmap scaled = logo.scaled(logoSize, logoSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
			p.drawPixmap((width() - scaled.width()) / 2, cy - scaled.height() - 18, scaled);
		}

		p.setPen(Qt::white);
		QFont titleFont = p.font();
		titleFont.setPointSize(24);
		titleFont.setBold(true);
		p.setFont(titleFont);
		p.drawText(QRect(0, cy, width(), 46), Qt::AlignCenter, QString::fromUtf8("ALTINBAŞ ÜNİVERSİTESİ"));

		p.setPen(QColor(253, 224, 71));
		QFont subFont = p.font();
		subFont.setPointSize(14);
		subFont.setBold(true);
		p.setFont(subFont);
		p.drawText(QRect(0, cy + 50, width(), 34), Qt::AlignCenter, QString::fromUtf8("Bilgi Teknolojileri ve Güvenliği Daire Başkanlığı"));

		p.setPen(QColor(226, 232, 240));
		QFont msgFont = p.font();
		msgFont.setPointSize(13);
		msgFont.setBold(false);
		p.setFont(msgFont);
		p.drawText(QRect(40, cy + 96, width() - 80, 44), Qt::AlignCenter, QString::fromUtf8("Ekran ders anlatımı / sınav için geçici olarak kilitlenmiştir."));
		break;
	}

	default:
		break;
	}
}
