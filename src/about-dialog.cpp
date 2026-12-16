/*
Multidestination Studio
Copyright (C) 2026 sebts

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "about-dialog.hpp"
#include "plugin-support.h"
#include "text.hpp"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>

namespace AboutDialog {

namespace {

constexpr const char *WEBSITE = "https://mds.sebtos.com";
constexpr const char *SOURCE = "https://github.com/sebts-574/multidestination-studio";

/* Charte du site : régie sombre, rouge Program, vert Preview. */
const QColor SCREEN("#0D0F14");
const QColor ROOM("#1B1F29");
const QColor INK("#14161C");
const QColor WIRE("#3A3F4E");
const QColor SOFT("#8C92A3");
const QColor LIGHT("#C9CCD6");
const QColor CONSOLE("#E8ECF0");
const QColor PGM("#E2382F");
const QColor PVW("#17A866");

/* Le logo (icon.svg du site), dessiné dans un carré de 512. */
class Logo : public QWidget {
public:
	explicit Logo(int size, QWidget *parent = nullptr) : QWidget(parent) { setFixedSize(size, size); }

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter p(this);
		p.setRenderHint(QPainter::Antialiasing);
		const double s = width() / 512.0;
		p.scale(s, s);
		p.setPen(Qt::NoPen);
		p.setBrush(SCREEN);
		p.drawRoundedRect(QRectF(0, 0, 512, 512), 112, 112);

		QPen frame(WIRE, 6);
		p.setPen(frame);
		p.setBrush(ROOM);
		p.drawRoundedRect(QRectF(64, 206, 124, 100), 18, 18);

		const QColor routes[3] = {PGM, LIGHT, PVW};
		const double ys[3] = {138, 256, 374};
		p.setBrush(Qt::NoBrush);
		for (int i = 0; i < 3; i++) {
			QPainterPath path(QPointF(188, 256));
			if (i == 1)
				path.lineTo(312, 256);
			else
				path.cubicTo(250, 256, 250, ys[i], 312, ys[i]);
			p.setPen(QPen(routes[i], 16, Qt::SolidLine, Qt::RoundCap));
			p.drawPath(path);
		}
		for (int i = 0; i < 3; i++) {
			p.setPen(frame);
			p.setBrush(ROOM);
			p.drawRoundedRect(QRectF(312, ys[i] - 38, 136, 76), 16, 16);
			p.setPen(Qt::NoPen);
			p.setBrush(routes[i]);
			p.drawEllipse(QPointF(348, ys[i]), 14, 14);
		}
	}
};

/* Bandeau rouge, gris, vert : les trois lignes du logo. */
class Band : public QWidget {
public:
	explicit Band(QWidget *parent = nullptr) : QWidget(parent) { setFixedHeight(3); }

protected:
	void paintEvent(QPaintEvent *) override
	{
		QPainter p(this);
		const int w = width();
		p.fillRect(0, 0, w / 3, 3, PGM);
		p.fillRect(w / 3, 0, w - 2 * (w / 3), 3, LIGHT);
		p.fillRect(w - w / 3, 0, w / 3, 3, PVW);
	}
};

QString Link(const char *url, const QString &text)
{
	return QString("<a href=\"%1\" style=\"color:#6FB8FF;\">%2</a>").arg(url, text.toHtmlEscaped());
}

} // namespace

void Show(QWidget *parent)
{
	QDialog dialog(parent);
	dialog.setWindowTitle(Tr("MDS.AboutTitle"));
	dialog.setObjectName("mdsAbout");
	dialog.setStyleSheet(
		QString("QDialog#mdsAbout { background: %1; }"
			"QDialog#mdsAbout QLabel { color: %2; background: transparent; }"
			"QDialog#mdsAbout QPushButton { color: #FFFFFF; background: %3; border: 1px solid #5E6472;"
			" border-radius: 5px; padding: 5px 20px; }"
			"QDialog#mdsAbout QPushButton:hover { background: #4A5062; }")
			.arg(ROOM.name(), CONSOLE.name(), WIRE.name()));

	auto *outer = new QVBoxLayout(&dialog);
	outer->setContentsMargins(0, 0, 0, 0);
	outer->setSpacing(0);
	outer->addWidget(new Band(&dialog));

	auto *body = new QVBoxLayout;
	body->setContentsMargins(26, 24, 26, 20);
	body->setSpacing(0);
	outer->addLayout(body);

	/* En-tête : logo, nom, devise, version installée. */
	auto *head = new QHBoxLayout;
	head->setSpacing(16);
	head->addWidget(new Logo(64, &dialog), 0, Qt::AlignTop);
	auto *titles = new QVBoxLayout;
	titles->setSpacing(2);
	auto *name = new QLabel("Multidestination Studio", &dialog);
	QFont nameFont = name->font();
	nameFont.setPointSizeF(nameFont.pointSizeF() * 1.6);
	nameFont.setWeight(QFont::DemiBold);
	name->setFont(nameFont);
	name->setStyleSheet("color: #FFFFFF;");
	titles->addWidget(name);
	auto *tagline = new QLabel(Tr("MDS.AboutTagline"), &dialog);
	tagline->setStyleSheet(QString("color: %1;").arg(LIGHT.name()));
	titles->addWidget(tagline);
	auto *version = new QLabel(QString("<span style=\"color:%1;\">&#9679;</span>&nbsp;%2")
					   .arg(PVW.name(), Tr("MDS.AboutVersion").arg(PLUGIN_VERSION).toHtmlEscaped()),
				   &dialog);
	version->setStyleSheet(QString("QLabel { color: %1; background: %2; border: 1px solid %3; border-radius: 4px;"
				       " padding: 2px 8px; }")
				       .arg(LIGHT.name(), SCREEN.name(), WIRE.name()));
	titles->addSpacing(6);
	titles->addWidget(version, 0, Qt::AlignLeft);
	head->addLayout(titles, 1);
	body->addLayout(head);

	/* Résumé du site. */
	auto *summary = new QLabel(Tr("MDS.AboutSummary"), &dialog);
	summary->setWordWrap(true);
	body->addSpacing(18);
	body->addWidget(summary);
	body->addSpacing(14);

	/* Détails. */
	auto *line = new QFrame(&dialog);
	line->setFixedHeight(1);
	line->setStyleSheet(QString("background: %1;").arg(WIRE.name()));
	body->addWidget(line);
	body->addSpacing(10);
	auto *details = new QLabel(&dialog);
	const QString row =
		"<tr><td style=\"color:%1; padding:3px 18px 3px 0;\">%2</td><td style=\"padding:3px 0;\">%3</td></tr>";
	details->setText("<table cellspacing=\"0\" cellpadding=\"0\">" +
			 row.arg(SOFT.name(), Tr("MDS.AboutDeveloper").toHtmlEscaped(), "sebts") +
			 row.arg(SOFT.name(), Tr("MDS.AboutWebsite").toHtmlEscaped(), Link(WEBSITE, "mds.sebtos.com")) +
			 row.arg(SOFT.name(), Tr("MDS.AboutSource").toHtmlEscaped(),
				 Link(SOURCE, "github.com/sebts-574/multidestination-studio")) +
			 row.arg(SOFT.name(), Tr("MDS.AboutLicense").toHtmlEscaped(), "GPL-2.0-or-later") + "</table>");
	details->setTextFormat(Qt::RichText);
	details->setTextInteractionFlags(Qt::TextBrowserInteraction);
	details->setOpenExternalLinks(true);
	body->addWidget(details);

	/* Non-affiliation, bien visible. */
	auto *notice = new QLabel(Tr("MDS.AboutNotAffiliated"), &dialog);
	notice->setWordWrap(true);
	notice->setStyleSheet(QString("QLabel { color: #FFFFFF; background: %1; border: 1px solid %2;"
				      " border-left: 3px solid %3; padding: 8px 12px; }")
				      .arg(SCREEN.name(), WIRE.name(), SOFT.name()));
	body->addSpacing(16);
	body->addWidget(notice);

	auto *buttons = new QHBoxLayout;
	buttons->addStretch(1);
	auto *close = new QPushButton(Tr("MDS.AboutClose"), &dialog);
	close->setDefault(true);
	QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
	buttons->addWidget(close);
	body->addSpacing(18);
	body->addLayout(buttons);

	dialog.setFixedWidth(480);
	dialog.adjustSize();
	dialog.setFixedSize(dialog.size());
	dialog.exec();
}

} // namespace AboutDialog
