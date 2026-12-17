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

#include "cues-dock.hpp"
#include "cues.hpp"
#include "cue-media.hpp"
#include "destination.hpp"
#include "tile-grid.hpp"
#include "dialogs.hpp"
#include "dock-style.hpp"
#include "manager.hpp"
#include "reorder-list.hpp"
#include "text.hpp"

#include <obs-frontend-api.h>

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>
#include <map>
#include <set>

namespace {

constexpr int ROW_CUE = 1;
constexpr int ROW_STEP = 2;
/* Lignes des éléments : type et média (UserRole + 2 / + 3). */
constexpr int ROLE_STEP_TYPE = Qt::UserRole + 2;
constexpr int ROLE_MEDIA = Qt::UserRole + 3;

QString MediaName(const std::string &id)
{
	CueMedia::Info info;
	return CueMedia::Get(id, info) ? QString::fromStdString(info.name) : Tr("MDS.CueMissingMedia");
}

QString SceneNameOf(const std::string &uuid)
{
	OBSSourceAutoRelease s = obs_get_source_by_uuid(uuid.c_str());
	return s ? QString::fromUtf8(obs_source_get_name(s)) : Tr("MDS.CueMissingScene");
}

QString TransitionLabel(const CueStep &step)
{
	if (step.transition == "cut")
		return Tr("MDS.Cut");
	QString name = Tr("MDS.CueDefault");
	if (!step.transition.empty()) {
		if (OBSSource tr = Manager::FindTransition(step.transition))
			name = QString::fromUtf8(obs_source_get_name(tr));
	}
	if (step.durationMs > 0)
		name += QString(" %1 ms").arg(step.durationMs);
	return name;
}

QString Seconds(int ms)
{
	return QString::number(ms / 1000.0, 'f', 1) + " s";
}

QString StepText(size_t index, const CueStep &step)
{
	const QString go = index > 0 && step.waitGo ? QString("[GO] ") : QString();
	if (step.type == CueStepMedia) {
		CueMedia::Info info;
		const bool ok = CueMedia::Get(step.media, info);
		const QString after =
			step.nextOnMediaEnd
				? Tr("MDS.CueMediaEndShort")
				: QString("%1 %2").arg(Tr("MDS.CuePostWaitShort")).arg(Seconds(step.postWaitMs));
		return QString("%1. %2%3 %4   ·   %5 %6 · %7 %8 / %9 · %10")
			.arg(index + 1)
			.arg(go)
			.arg(ok && info.audioOnly ? Tr("MDS.CueAudioTag") : Tr("MDS.CueVideoTag"))
			.arg(MediaName(step.media))
			.arg(Tr("MDS.CuePreWaitShort"))
			.arg(Seconds(step.preWaitMs))
			.arg(Tr("MDS.CueFadeShort"))
			.arg(Seconds(ok ? info.fadeInMs : 0))
			.arg(Seconds(ok ? info.fadeOutMs : 0))
			.arg(after);
	}
	if (step.type == CueStepStop) {
		const QString target = step.media.empty() ? Tr("MDS.CueAllMedia") : MediaName(step.media);
		const QString fade = step.fadeMs < 0 ? Tr("MDS.CueFadeOwn") : Seconds(step.fadeMs);
		return QString("%1. %2%3 %4   ·   %5 %6 · %7 %8 · %9 %10")
			.arg(index + 1)
			.arg(go)
			.arg(Tr("MDS.CueStopTag"))
			.arg(target)
			.arg(Tr("MDS.CuePreWaitShort"))
			.arg(Seconds(step.preWaitMs))
			.arg(Tr("MDS.CueFadeShort"))
			.arg(fade)
			.arg(Tr("MDS.CuePostWaitShort"))
			.arg(Seconds(step.postWaitMs));
	}
	const QString after = step.nextOnMediaEnd
				      ? Tr("MDS.CueMediaEndShort")
				      : QString("%1 %2").arg(Tr("MDS.CuePostWaitShort")).arg(Seconds(step.postWaitMs));
	/* Première scène : transition de ce qui lance la cue. */
	const QString transition = index == 0 ? Tr("MDS.CueFirstTransitionShort") : TransitionLabel(step);
	return QString("%1. %2%3   ·   %4 %5 · %6 · %7")
		.arg(index + 1)
		.arg(index > 0 && step.waitGo ? QString("[GO] ") : QString())
		.arg(SceneNameOf(step.scene))
		.arg(Tr("MDS.CuePreWaitShort"))
		.arg(Seconds(step.preWaitMs))
		.arg(transition)
		.arg(after);
}

/* ---- Fenêtre d'édition d'une cue ---- */

enum Column { COL_SCENE, COL_START, COL_PRE, COL_TRANSITION, COL_DURATION, COL_MEDIA, COL_POST, COL_COUNT };

QComboBox *SceneCombo(const std::string &current, QWidget *parent)
{
	auto *combo = new QComboBox(parent);
	for (auto &s : Manager::MainScenes()) {
		combo->addItem(QString::fromUtf8(obs_source_get_name(s)), QString::fromUtf8(obs_source_get_uuid(s)));
		if (current == obs_source_get_uuid(s))
			combo->setCurrentIndex(combo->count() - 1);
	}
	return combo;
}

/* « Default » puis toutes les transitions d'OBS (UserRole + 1 : durée
 * fixe, comme Cut). */
QComboBox *TransitionCombo(const std::string &current, QWidget *parent)
{
	auto *combo = new QComboBox(parent);
	combo->addItem(Tr("MDS.CueDefault"), QString());
	struct obs_frontend_source_list list = {};
	obs_frontend_get_transitions(&list);
	for (size_t i = 0; i < list.sources.num; i++) {
		obs_source_t *tr = list.sources.array[i];
		const bool cut = strcmp(obs_source_get_id(tr), "cut_transition") == 0;
		combo->addItem(QString::fromUtf8(obs_source_get_name(tr)),
			       cut ? QString("cut") : QString::fromUtf8(obs_source_get_uuid(tr)));
		combo->setItemData(combo->count() - 1, cut || obs_transition_fixed(tr), Qt::UserRole + 1);
	}
	obs_frontend_source_list_free(&list);
	const int index = combo->findData(QString::fromStdString(current));
	combo->setCurrentIndex(index >= 0 ? index : 0);
	return combo;
}

/* Durée selon la transition, comme le dock d'OBS : Default -> durée par
 * défaut (non modifiable) ; transition fixe (Cut) -> grisée ; autre ->
 * modifiable (300 ms proposés). */
void UpdateDurationField(QComboBox *transition, QSpinBox *duration)
{
	const QString data = transition->currentData().toString();
	const bool fixed = transition->currentData(Qt::UserRole + 1).toBool();
	if (data.isEmpty()) {
		duration->setSpecialValueText(Tr("MDS.CueDefault"));
		duration->setValue(0);
		duration->setEnabled(false);
	} else if (fixed) {
		duration->setSpecialValueText(QString());
		if (duration->value() == 0)
			duration->setValue(obs_frontend_get_transition_duration());
		duration->setEnabled(false);
	} else {
		duration->setSpecialValueText(QString());
		if (duration->value() == 0)
			duration->setValue(300);
		duration->setEnabled(true);
	}
}

QDoubleSpinBox *SecondsSpin(int ms, QWidget *parent)
{
	auto *spin = new QDoubleSpinBox(parent);
	spin->setRange(0.0, 3600.0);
	spin->setDecimals(1);
	spin->setSingleStep(0.5);
	spin->setSuffix(" s");
	spin->setValue(ms / 1000.0);
	return spin;
}

class CueEditor : public QDialog {
public:
	CueEditor(QWidget *parent, const Cue &cue) : QDialog(parent)
	{
		setWindowTitle(Tr("MDS.CueEditTitle"));
		resize(860, 460);
		auto *root = new QVBoxLayout(this);
		auto *form = new QFormLayout();
		name = new QLineEdit(QString::fromStdString(cue.name), this);
		form->addRow(Tr("MDS.Name"), name);
		root->addLayout(form);

		table = new QTableWidget(0, COL_COUNT, this);
		DockStyle::NoFocusFrame(table);
		table->setHorizontalHeaderLabels({Tr("MDS.CueElement"), Tr("MDS.CueStart"), Tr("MDS.CuePreWait"),
						  Tr("MDS.CueTransition"), Tr("MDS.CueDuration"), Tr("MDS.CueMediaEnd"),
						  Tr("MDS.CuePostWait")});
		table->horizontalHeader()->setSectionResizeMode(COL_SCENE, QHeaderView::Stretch);
		table->horizontalHeader()->setSectionResizeMode(COL_TRANSITION, QHeaderView::Stretch);
		table->verticalHeader()->setVisible(true);
		table->setSelectionBehavior(QAbstractItemView::SelectRows);
		table->setSelectionMode(QAbstractItemView::SingleSelection);
		root->addWidget(table, 1);
		Populate(cue.steps);

		auto *rowButtons = new QHBoxLayout();
		auto *add = new QPushButton(Tr("MDS.CueAddScene"), this);
		auto *addMedia = new QPushButton(Tr("MDS.CueAddMedia"), this);
		auto *addStop = new QPushButton(Tr("MDS.CueAddStop"), this);
		auto *remove = new QPushButton(Tr("MDS.CueRemoveScene"), this);
		auto *up = new QPushButton(Tr("MDS.MoveUp"), this);
		auto *down = new QPushButton(Tr("MDS.MoveDown"), this);
		rowButtons->addWidget(add);
		rowButtons->addWidget(addMedia);
		rowButtons->addWidget(addStop);
		rowButtons->addWidget(remove);
		rowButtons->addStretch(1);
		rowButtons->addWidget(up);
		rowButtons->addWidget(down);
		root->addLayout(rowButtons);
		connect(add, &QPushButton::clicked, this, [this]() {
			auto steps = Collect();
			CueStep step;
			auto scenes = Manager::MainScenes();
			if (!scenes.empty())
				step.scene = obs_source_get_uuid(scenes.front());
			steps.push_back(step);
			Populate(steps);
			table->selectRow(int(steps.size()) - 1);
		});
		connect(addMedia, &QPushButton::clicked, this, [this]() {
			const QStringList files = QFileDialog::getOpenFileNames(this, Tr("MDS.CueAddMedia"), QString(),
										Tr("MDS.CueMediaFilter"));
			if (files.isEmpty())
				return;
			auto steps = Collect();
			for (const QString &file : files) {
				const std::string id = CueMedia::Create(file.toStdString());
				if (id.empty())
					continue;
				CueStep step;
				step.type = CueStepMedia;
				step.media = id;
				steps.push_back(step);
			}
			Populate(steps);
			table->selectRow(int(steps.size()) - 1);
		});
		connect(addStop, &QPushButton::clicked, this, [this]() {
			auto steps = Collect();
			CueStep step;
			step.type = CueStepStop;
			steps.push_back(step);
			Populate(steps);
			table->selectRow(int(steps.size()) - 1);
		});
		connect(remove, &QPushButton::clicked, this, [this]() {
			const int row = table->currentRow();
			auto steps = Collect();
			if (row < 0 || size_t(row) >= steps.size())
				return;
			steps.erase(steps.begin() + row);
			Populate(steps);
		});
		auto move = [this](int delta) {
			const int row = table->currentRow();
			auto steps = Collect();
			const int target = row + delta;
			if (row < 0 || target < 0 || size_t(target) >= steps.size())
				return;
			std::swap(steps[size_t(row)], steps[size_t(target)]);
			Populate(steps);
			table->selectRow(target);
		};
		connect(up, &QPushButton::clicked, this, [move]() { move(-1); });
		connect(down, &QPushButton::clicked, this, [move]() { move(1); });

		auto *note = new QLabel(Tr("MDS.CueEditNote"), this);
		note->setWordWrap(true);
		root->addWidget(note);

		auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
		buttons->button(QDialogButtonBox::Ok)->setText(Tr("MDS.Save"));
		buttons->button(QDialogButtonBox::Cancel)->setText(Tr("MDS.Cancel"));
		connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
		root->addWidget(buttons);
		Dialogs::GuardEnterKey(this);
	}

	QString Name() const { return name->text().trimmed(); }

	std::vector<CueStep> Collect() const
	{
		std::vector<CueStep> steps;
		for (int r = 0; r < table->rowCount(); r++) {
			CueStep s;
			QWidget *first = table->cellWidget(r, COL_SCENE);
			s.type = first->property("mdsType").toInt();
			auto *pre = static_cast<QDoubleSpinBox *>(table->cellWidget(r, COL_PRE));
			auto *post = static_cast<QDoubleSpinBox *>(table->cellWidget(r, COL_POST));
			auto *media = table->cellWidget(r, COL_MEDIA)->findChild<QCheckBox *>();
			s.preWaitMs = int(pre->value() * 1000.0 + 0.5);
			s.postWaitMs = int(post->value() * 1000.0 + 0.5);
			s.nextOnMediaEnd = media && media->isEnabled() && media->isChecked();
			auto *start = static_cast<QComboBox *>(table->cellWidget(r, COL_START));
			s.waitGo = r > 0 && start && start->currentData().toString() == "go";
			if (s.type == CueStepMedia) {
				s.media = first->property("mdsMedia").toString().toStdString();
			} else if (s.type == CueStepStop) {
				s.media = static_cast<QComboBox *>(first)->currentData().toString().toStdString();
				auto *fade = table->cellWidget(r, COL_TRANSITION)->findChild<QSpinBox *>();
				s.fadeMs = fade ? fade->value() : -1;
			} else {
				auto *scene = static_cast<QComboBox *>(first);
				auto *tr = static_cast<QComboBox *>(table->cellWidget(r, COL_TRANSITION));
				auto *dur = static_cast<QSpinBox *>(table->cellWidget(r, COL_DURATION));
				s.scene = scene->currentData().toString().toStdString();
				s.transition = tr->currentData().toString().toStdString();
				s.durationMs = dur->isEnabled() ? dur->value() : 0;
			}
			steps.push_back(s);
		}
		return steps;
	}

	/* Fondus d'entrée / sortie des médias (réglages des médias). */
	void ApplyMediaFades() const
	{
		for (int r = 0; r < table->rowCount(); r++) {
			QWidget *first = table->cellWidget(r, COL_SCENE);
			if (first->property("mdsType").toInt() != CueStepMedia)
				continue;
			QWidget *cell = table->cellWidget(r, COL_TRANSITION);
			auto *in = cell->findChild<QSpinBox *>("fadeIn");
			auto *out = cell->findChild<QSpinBox *>("fadeOut");
			if (in && out)
				CueMedia::SetFades(first->property("mdsMedia").toString().toStdString(), in->value(),
						   out->value());
		}
	}

private:
	static QSpinBox *MsSpin(int ms, int min, QWidget *parent)
	{
		auto *spin = new QSpinBox(parent);
		spin->setRange(min, 20000);
		spin->setSingleStep(100);
		spin->setSuffix(" ms");
		spin->setValue(ms);
		return spin;
	}

	void Populate(const std::vector<CueStep> &steps)
	{
		/* Fondus des médias déjà réglés dans cette fenêtre. */
		std::map<std::string, std::pair<int, int>> fades;
		for (int r = 0; r < table->rowCount(); r++) {
			QWidget *first = table->cellWidget(r, COL_SCENE);
			if (!first || first->property("mdsType").toInt() != CueStepMedia)
				continue;
			QWidget *cell = table->cellWidget(r, COL_TRANSITION);
			auto *in = cell->findChild<QSpinBox *>("fadeIn");
			auto *out = cell->findChild<QSpinBox *>("fadeOut");
			if (in && out)
				fades[first->property("mdsMedia").toString().toStdString()] = {in->value(),
											       out->value()};
		}
		table->setRowCount(0);
		table->setRowCount(int(steps.size()));
		for (size_t i = 0; i < steps.size(); i++) {
			const CueStep &s = steps[i];
			const int r = int(i);
			/* Départ : à la suite de l'élément précédent, ou sur GO (barre
			 * espace). Le premier part avec la cue. */
			auto *start = new QComboBox(table);
			if (i == 0) {
				start->addItem(Tr("MDS.CueStartLaunch"), QString("auto"));
				start->setEnabled(false);
			} else {
				start->addItem(Tr("MDS.CueStartAuto"), QString("auto"));
				start->addItem(Tr("MDS.CueStartGo"), QString("go"));
				start->setCurrentIndex(s.waitGo ? 1 : 0);
			}
			start->setToolTip(Tr("MDS.CueStartTip"));
			table->setCellWidget(r, COL_START, start);
			table->setCellWidget(r, COL_PRE, SecondsSpin(s.preWaitMs, table));

			/* Fin du média -> élément suivant (remplace le post-délai). */
			auto *mediaCell = new QWidget(table);
			auto *mediaLayout = new QHBoxLayout(mediaCell);
			mediaLayout->setContentsMargins(0, 0, 0, 0);
			auto *media = new QCheckBox(mediaCell);
			media->setChecked(s.nextOnMediaEnd);
			media->setToolTip(Tr("MDS.CueMediaEndTip"));
			mediaLayout->addWidget(media, 0, Qt::AlignCenter);
			table->setCellWidget(r, COL_MEDIA, mediaCell);
			QDoubleSpinBox *post = SecondsSpin(s.postWaitMs, table);
			post->setEnabled(!s.nextOnMediaEnd);
			connect(media, &QCheckBox::toggled, post, [post](bool on) { post->setEnabled(!on); });
			table->setCellWidget(r, COL_POST, post);

			if (s.type == CueStepMedia) {
				CueMedia::Info info;
				CueMedia::Get(s.media, info);
				auto *label = new QLabel(QString("%1 %2")
								 .arg(info.audioOnly ? Tr("MDS.CueAudioTag")
										     : Tr("MDS.CueVideoTag"))
								 .arg(MediaName(s.media)),
							 table);
				label->setProperty("mdsType", CueStepMedia);
				label->setProperty("mdsMedia", QString::fromStdString(s.media));
				label->setContentsMargins(6, 0, 6, 0);
				table->setCellWidget(r, COL_SCENE, label);
				int fadeIn = info.fadeInMs;
				int fadeOut = info.fadeOutMs;
				if (auto f = fades.find(s.media); f != fades.end()) {
					fadeIn = f->second.first;
					fadeOut = f->second.second;
				}
				auto *cell = new QWidget(table);
				auto *h = new QHBoxLayout(cell);
				h->setContentsMargins(0, 0, 0, 0);
				QSpinBox *in = MsSpin(fadeIn, 0, cell);
				in->setObjectName("fadeIn");
				in->setPrefix(Tr("MDS.CueFadeInPrefix"));
				in->setToolTip(Tr("MDS.CueFadeInTip"));
				QSpinBox *out = MsSpin(fadeOut, 0, cell);
				out->setObjectName("fadeOut");
				out->setPrefix(Tr("MDS.CueFadeOutPrefix"));
				out->setToolTip(Tr("MDS.CueFadeOutTip"));
				h->addWidget(in);
				h->addWidget(out);
				table->setCellWidget(r, COL_TRANSITION, cell);
				auto *none = new QWidget(table);
				table->setCellWidget(r, COL_DURATION, none);
				continue;
			}
			if (s.type == CueStepStop) {
				auto *target = new QComboBox(table);
				target->setProperty("mdsType", CueStepStop);
				target->addItem(Tr("MDS.CueAllMedia"), QString());
				for (const auto &m : CueMedia::All())
					target->addItem(QString::fromStdString(m.name), QString::fromStdString(m.id));
				const int ti = target->findData(QString::fromStdString(s.media));
				target->setCurrentIndex(ti >= 0 ? ti : 0);
				target->setToolTip(Tr("MDS.CueStopTargetTip"));
				table->setCellWidget(r, COL_SCENE, target);
				auto *cell = new QWidget(table);
				auto *h = new QHBoxLayout(cell);
				h->setContentsMargins(0, 0, 0, 0);
				QSpinBox *fade = MsSpin(s.fadeMs, -1, cell);
				fade->setSpecialValueText(Tr("MDS.CueFadeOwn"));
				fade->setPrefix(Tr("MDS.CueFadeOutPrefix"));
				fade->setToolTip(Tr("MDS.CueStopFadeTip"));
				h->addWidget(fade);
				table->setCellWidget(r, COL_TRANSITION, cell);
				table->setCellWidget(r, COL_DURATION, new QWidget(table));
				/* Pas de média à attendre. */
				media->setChecked(false);
				media->setEnabled(false);
				post->setEnabled(true);
				continue;
			}

			QComboBox *scene = SceneCombo(s.scene, table);
			scene->setProperty("mdsType", CueStepScene);
			table->setCellWidget(r, COL_SCENE, scene);
			QComboBox *tr = TransitionCombo(s.transition, table);
			table->setCellWidget(r, COL_TRANSITION, tr);
			auto *dur = new QSpinBox(table);
			dur->setRange(0, 20000);
			dur->setSingleStep(50);
			dur->setSuffix(" ms");
			dur->setValue(s.durationMs);
			table->setCellWidget(r, COL_DURATION, dur);
			UpdateDurationField(tr, dur);
			connect(tr, &QComboBox::currentIndexChanged, dur,
				[tr, dur]() { UpdateDurationField(tr, dur); });
			/* Première scène : pas de transition propre. Elle suit ce qui
			 * lance la cue (Transition, transition rapide, lecture). */
			if (i == 0) {
				tr->clear();
				tr->addItem(Tr("MDS.CueFirstTransition"), QString());
				tr->setEnabled(false);
				tr->setToolTip(Tr("MDS.CueFirstTransitionTip"));
				dur->setEnabled(false);
				dur->setToolTip(Tr("MDS.CueFirstTransitionTip"));
			}
		}
		table->resizeColumnToContents(COL_START);
		table->resizeColumnToContents(COL_PRE);
		table->resizeColumnToContents(COL_DURATION);
		table->resizeColumnToContents(COL_POST);
		table->resizeColumnToContents(COL_MEDIA);
	}

	QLineEdit *name = nullptr;
	QTableWidget *table = nullptr;
};

bool EditCueDialog(QWidget *parent, Cue &cue)
{
	CueEditor editor(parent, cue);
	if (editor.exec() != QDialog::Accepted) {
		/* Médias ajoutés puis abandonnés. */
		CueEngine::Get().CollectMedia();
		return false;
	}
	const QString n = editor.Name();
	if (!n.isEmpty())
		cue.name = n.toStdString();
	cue.steps = editor.Collect();
	editor.ApplyMediaFades();
	return true;
}

} // namespace

/* ------------------------------------------------------------------ */

CuesPanel::CuesPanel(QWidget *parent) : QWidget(parent)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);

	tree = new OrganizerTree(this);
	tree->setContextMenuPolicy(Qt::CustomContextMenu);
	DockStyle::StyleTree(tree);
	tree->onDelete = [this]() {
		RemoveSelected();
	};
	tree->onMove = [this](QTreeWidgetItem *target, int position) {
		MoveRows(target, position);
	};
	/* Fichiers déposés : médias ajoutés à la cue visée (ou nouvelle cue). */
	tree->onFilesDropped = [this](QTreeWidgetItem *target, const QStringList &files) {
		AddFiles(target, files);
	};

	CueEngine &engine = CueEngine::Get();
	/* Cliquer sur une cue l'arme : sa première scène passe en Aperçu. */
	connect(tree, &QTreeWidget::itemSelectionChanged, this, [this]() {
		if (refreshing)
			return;
		UpdateMediaEdit();
		QTreeWidgetItem *row = tree->currentItem();
		if (!row || !row->isSelected() || !Manager::Get().CuesEnabled())
			return;
		const std::string id = CurrentCueId();
		if (!id.empty() && id != CueEngine::Get().ArmedId())
			CueEngine::Get().Arm(id);
	});
	/* Clic sur la cue déjà sélectionnée (l'Aperçu a changé entre-temps) :
	 * elle repasse en Aperçu. */
	connect(tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *) {
		if (refreshing || !Manager::Get().CuesEnabled())
			return;
		const std::string id = CurrentCueId();
		if (!id.empty() && id != CueEngine::Get().ArmedId())
			CueEngine::Get().Arm(id);
	});
	/* Double-clic : propriétés d'un média, sinon la fenêtre de la cue. */
	connect(tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *) {
		const std::string mediaId = CurrentMediaId();
		if (OBSSource src = mediaId.empty() ? OBSSource() : CueMedia::SourceOf(mediaId)) {
			if (TileWidget::openProperties)
				TileWidget::openProperties(src);
			else
				obs_frontend_open_source_properties(src);
			return;
		}
		EditCue(CurrentCueId());
	});
	connect(tree, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
		QMenu menu(this);
		connect(menu.addAction(Tr("MDS.CueNew")), &QAction::triggered, this, &CuesPanel::NewCue);
		const std::string id = CurrentCueId();
		const std::string mediaId = CurrentMediaId();
		if (OBSSource src = mediaId.empty() ? OBSSource() : CueMedia::SourceOf(mediaId)) {
			OBSWeakSource weak = OBSGetWeakRef(src);
			connect(menu.addAction(Tr("MDS.Properties")), &QAction::triggered, this, [weak]() {
				if (OBSSource s = OBSGetStrongRef(weak)) {
					if (TileWidget::openProperties)
						TileWidget::openProperties(s);
					else
						obs_frontend_open_source_properties(s);
				}
			});
			CueMedia::Info info;
			if (CueMedia::Get(mediaId, info) && !info.audioOnly) {
				QMenu *where = menu.addMenu(Tr("MDS.CueShowIn"));
				for (Destination *d : Manager::Get().Destinations()) {
					if (!d->Attached() || (d->IsMain() && d->Disabled()))
						continue;
					QAction *a = where->addAction(QString::fromStdString(d->Name()));
					a->setCheckable(true);
					a->setChecked(CueMedia::Shown(mediaId, d));
					connect(a, &QAction::toggled, this,
						[mediaId, d](bool on) { CueMedia::SetShown(mediaId, d, on); });
				}
			}
			menu.addSeparator();
		}
		if (!id.empty()) {
			connect(menu.addAction(Tr("MDS.CueEdit")), &QAction::triggered, this,
				[this, id]() { EditCue(id); });
			connect(menu.addAction(Tr("MDS.CueGo")), &QAction::triggered, this,
				[id]() { CueEngine::Get().Go(id, false); });
			menu.addSeparator();
			connect(menu.addAction(Tr("MDS.CueRemove")), &QAction::triggered, this,
				&CuesPanel::RemoveSelected);
		}
		if (CueEngine::Get().Running()) {
			menu.addSeparator();
			connect(menu.addAction(Tr("MDS.CueStop")), &QAction::triggered, this,
				[]() { CueEngine::Get().StopWithFade(); });
		}
		if (CueEngine::Get().Running() || CueMedia::AnyPlaying()) {
			connect(menu.addAction(Tr("MDS.CueStopAll")), &QAction::triggered, this,
				[]() { CueEngine::Get().StopAll(); });
		}
		menu.exec(tree->viewport()->mapToGlobal(pos));
	});
	connect(&engine, &CueEngine::cuesChanged, this, &CuesPanel::Refresh);
	connect(&engine, &CueEngine::stateChanged, this, &CuesPanel::UpdateState);
	connect(&engine, &CueEngine::progressChanged, this, &CuesPanel::UpdateState);
	connect(&Manager::Get(), &Manager::scenesChanged, this, &CuesPanel::Refresh);
	connect(CueMedia::Signals(), &CueMedia::Notifier::changed, this, &CuesPanel::UpdateState);
	connect(CueMedia::Signals(), &CueMedia::Notifier::stateChanged, this, &CuesPanel::UpdateState);

	QStyle *st = style();
	QToolBar *bar = DockStyle::Toolbar(this);
	DockStyle::AddAction(bar, "icon-plus", DockStyle::PlusIcon(), Tr("MDS.CueNew"), [this]() { NewCue(); });
	DockStyle::AddAction(bar, "icon-trash", st->standardIcon(QStyle::SP_TrashIcon), Tr("MDS.CueRemove"),
			     [this]() { RemoveSelected(); });
	DockStyle::AddAction(bar, "icon-gear", st->standardIcon(QStyle::SP_FileDialogDetailedView), Tr("MDS.CueEdit"),
			     [this]() { EditCue(CurrentCueId()); });
	bar->addSeparator();
	DockStyle::AddAction(bar, "icon-media-play", st->standardIcon(QStyle::SP_MediaPlay), Tr("MDS.CueGo"), [this]() {
		const std::string id = CurrentCueId();
		if (!id.empty())
			CueEngine::Get().Go(id, false);
	});
	DockStyle::AddAction(bar, "icon-media-next", st->standardIcon(QStyle::SP_MediaSkipForward), Tr("MDS.CueGoNext"),
			     []() {
				     if (Manager::Get().CuesEnabled())
					     CueEngine::Get().GoNext();
			     });
	DockStyle::AddAction(bar, "icon-media-stop", st->standardIcon(QStyle::SP_MediaStop), Tr("MDS.CueStop"),
			     []() { CueEngine::Get().StopWithFade(); });
	DockStyle::AddAction(bar, "icon-media-stop-all", st->standardIcon(QStyle::SP_BrowserStop), Tr("MDS.CueStopAll"),
			     []() { CueEngine::Get().StopAll(); });
	bar->addSeparator();
	DockStyle::AddAction(bar, "icon-up", st->standardIcon(QStyle::SP_ArrowUp), Tr("MDS.MoveUp"),
			     [this]() { MoveCue(-1); });
	DockStyle::AddAction(bar, "icon-down", st->standardIcon(QStyle::SP_ArrowDown), Tr("MDS.MoveDown"),
			     [this]() { MoveCue(1); });

	layout->addWidget(tree, 1);
	layout->addWidget(bar);
	Refresh();
}

std::string CuesPanel::CurrentMediaId() const
{
	QTreeWidgetItem *row = tree->currentItem();
	if (!row || !row->parent() || row->data(0, ROLE_STEP_TYPE).toInt() != CueStepMedia)
		return {};
	return row->data(0, ROLE_MEDIA).toString().toStdString();
}

/* Élément média (vidéo) sélectionné : réglage de sa position dans les
 * Aperçus ; sinon, fin du réglage. */
void CuesPanel::UpdateMediaEdit()
{
	QTreeWidgetItem *row = tree->currentItem();
	const std::string mediaId = row && row->isSelected() ? CurrentMediaId() : std::string();
	if (mediaId.empty())
		CueMedia::EndEdit();
	else
		CueMedia::BeginEdit(mediaId);
}

void CuesPanel::AddFiles(QTreeWidgetItem *target, const QStringList &files)
{
	std::vector<CueStep> added;
	for (const QString &file : files) {
		const std::string id = CueMedia::Create(file.toStdString());
		if (id.empty())
			continue;
		CueStep step;
		step.type = CueStepMedia;
		step.media = id;
		added.push_back(step);
	}
	if (added.empty())
		return;
	auto cues = CueEngine::Get().Cues();
	std::string cueId;
	if (target) {
		QTreeWidgetItem *top = target->parent() ? target->parent() : target;
		cueId = top->data(0, Qt::UserRole).toString().toStdString();
	}
	bool found = false;
	for (auto &c : cues) {
		if (c.id != cueId)
			continue;
		c.steps.insert(c.steps.end(), added.begin(), added.end());
		found = true;
	}
	if (!found) {
		/* Zone vide : une nouvelle cue, au nom du premier fichier. */
		Cue cue;
		cue.id = CueEngine::NewId();
		cue.name = QFileInfo(files.front()).completeBaseName().toStdString();
		cue.steps = added;
		cueId = cue.id;
		cues.push_back(cue);
	}
	CueEngine::Get().SetCues(cues);
	/* La cue s'ouvre pour montrer ses nouveaux éléments. */
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		if (tree->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString() == cueId)
			tree->topLevelItem(i)->setExpanded(true);
	}
}

std::string CuesPanel::CurrentCueId() const
{
	QTreeWidgetItem *row = tree->currentItem();
	if (!row)
		return {};
	if (row->parent())
		row = row->parent();
	return row->data(0, Qt::UserRole).toString().toStdString();
}

void CuesPanel::Refresh()
{
	const std::string current = CurrentCueId();
	/* Élément sélectionné (média en cours de réglage, par exemple). */
	int currentStep = -1;
	if (QTreeWidgetItem *row = tree->currentItem(); row && row->parent() && row->isSelected())
		currentStep = row->parent()->indexOfChild(row);
	std::set<std::string> expanded;
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		if (tree->topLevelItem(i)->isExpanded())
			expanded.insert(tree->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString());
	}

	refreshing = true;
	const QSignalBlocker blocker(tree);
	tree->clear();
	for (const Cue &cue : CueEngine::Get().Cues()) {
		auto *row = new QTreeWidgetItem();
		row->setText(0, QString::fromStdString(cue.name));
		row->setData(0, Qt::UserRole, QString::fromStdString(cue.id));
		row->setData(0, Qt::UserRole + 1, ROW_CUE);
		row->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsDragEnabled);
		row->setData(0, OrganizerTree::ContainerRole, true);
		for (size_t i = 0; i < cue.steps.size(); i++) {
			auto *child = new QTreeWidgetItem();
			child->setText(0, StepText(i, cue.steps[i]));
			child->setToolTip(0, child->text(0));
			child->setData(0, Qt::UserRole + 1, ROW_STEP);
			child->setData(0, ROLE_STEP_TYPE, cue.steps[i].type);
			child->setData(0, ROLE_MEDIA, QString::fromStdString(cue.steps[i].media));
			child->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
			row->addChild(child);
		}
		tree->addTopLevelItem(row);
		row->setExpanded(expanded.count(cue.id) > 0);
		if (cue.id == current) {
			if (currentStep >= 0 && currentStep < row->childCount())
				tree->setCurrentItem(row->child(currentStep));
			else
				tree->setCurrentItem(row);
		}
	}
	refreshing = false;
	UpdateMediaEdit();
	UpdateState();
}

/* Cue armée (en Aperçu) en gras, cue et étape en cours marquées « ▶ ». */
void CuesPanel::UpdateState()
{
	const CueEngine &engine = CueEngine::Get();
	const QSignalBlocker blocker(tree);
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		QTreeWidgetItem *row = tree->topLevelItem(i);
		const std::string id = row->data(0, Qt::UserRole).toString().toStdString();
		const Cue *cue = engine.Find(id);
		if (!cue)
			continue;
		const bool running = engine.RunningId() == id;
		if (running && !row->isExpanded())
			row->setExpanded(true);
		QFont font = row->font(0);
		font.setBold(engine.ArmedId() == id || running);
		row->setFont(0, font);
		row->setText(0, (running ? QString("▶ ") : QString()) + QString::fromStdString(cue->name));
		for (int k = 0; k < row->childCount() && size_t(k) < cue->steps.size(); k++) {
			const bool current = running && engine.RunningStep() == k;
			QFont f = row->child(k)->font(0);
			f.setBold(current);
			row->child(k)->setFont(0, f);
			const CueStep &step = cue->steps[size_t(k)];
			QString text = StepText(size_t(k), step);
			/* Média en lecture (il peut jouer après la fin de sa cue). */
			if (step.type == CueStepMedia && CueMedia::Playing(step.media) && !current)
				text = "♪ " + text;
			/* Étape en cours : son état (attente, média 0:12 / 0:45). */
			if (current) {
				const QString status = engine.StatusText();
				text = "▶ " + text + (status.isEmpty() ? QString() : "   " + status);
			}
			if (row->child(k)->text(0) != text)
				row->child(k)->setText(0, text);
		}
	}
}

void CuesPanel::NewCue()
{
	Cue cue;
	cue.id = CueEngine::NewId();
	cue.name = QString("%1 %2").arg(Tr("MDS.Cue")).arg(CueEngine::Get().Cues().size() + 1).toStdString();
	/* Les scènes sélectionnées dans le dock Scènes servent de départ. */
	if (selectedScenes) {
		for (const std::string &uuid : selectedScenes()) {
			CueStep step;
			step.scene = uuid;
			cue.steps.push_back(step);
		}
	}
	if (!EditCueDialog(this, cue))
		return;
	auto cues = CueEngine::Get().Cues();
	cues.push_back(cue);
	CueEngine::Get().SetCues(cues);
}

void CuesPanel::EditCue(const std::string &id)
{
	const Cue *found = CueEngine::Get().Find(id);
	if (!found)
		return;
	Cue cue = *found;
	if (!EditCueDialog(this, cue))
		return;
	auto cues = CueEngine::Get().Cues();
	for (auto &c : cues) {
		if (c.id == id)
			c = cue;
	}
	CueEngine::Get().SetCues(cues);
}

void CuesPanel::RemoveSelected()
{
	std::set<std::string> ids;
	for (QTreeWidgetItem *row : tree->selectedItems()) {
		QTreeWidgetItem *top = row->parent() ? row->parent() : row;
		ids.insert(top->data(0, Qt::UserRole).toString().toStdString());
	}
	if (ids.empty())
		return;
	const QString question = ids.size() == 1 ? Tr("MDS.CueConfirmRemove")
						 : Tr("MDS.CueConfirmRemoveMany").arg(int(ids.size()));
	if (QMessageBox::question(this, Tr("MDS.CueRemove"), question) != QMessageBox::Yes)
		return;
	auto cues = CueEngine::Get().Cues();
	if (ids.count(CueEngine::Get().RunningId()))
		CueEngine::Get().Stop();
	cues.erase(std::remove_if(cues.begin(), cues.end(), [&](const Cue &c) { return ids.count(c.id) > 0; }),
		   cues.end());
	CueEngine::Get().SetCues(cues);
}

void CuesPanel::MoveCue(int delta)
{
	const std::string id = CurrentCueId();
	auto cues = CueEngine::Get().Cues();
	for (size_t i = 0; i < cues.size(); i++) {
		if (cues[i].id != id)
			continue;
		const long target = long(i) + delta;
		if (target < 0 || size_t(target) >= cues.size())
			return;
		std::swap(cues[i], cues[size_t(target)]);
		CueEngine::Get().SetCues(cues);
		return;
	}
}

/* Glisser-déposer : seules les cues se déplacent (pas leurs étapes). */
void CuesPanel::MoveRows(QTreeWidgetItem *target, int position)
{
	std::vector<std::string> dragged;
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		if (tree->topLevelItem(i)->isSelected())
			dragged.push_back(tree->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString());
	}
	if (dragged.empty())
		return;
	auto cues = CueEngine::Get().Cues();
	std::vector<Cue> moving;
	std::vector<Cue> rest;
	for (const Cue &c : cues) {
		if (std::find(dragged.begin(), dragged.end(), c.id) != dragged.end())
			moving.push_back(c);
		else
			rest.push_back(c);
	}
	size_t insertAt = rest.size();
	if (target && position != OrganizerTree::DropViewport) {
		QTreeWidgetItem *top = target->parent() ? target->parent() : target;
		const std::string anchor = top->data(0, Qt::UserRole).toString().toStdString();
		const bool below = position == OrganizerTree::DropBelow || target->parent() != nullptr;
		for (size_t i = 0; i < rest.size(); i++) {
			if (rest[i].id == anchor)
				insertAt = i + (below ? 1 : 0);
		}
		if (std::find(dragged.begin(), dragged.end(), anchor) != dragged.end())
			return;
	}
	rest.insert(rest.begin() + long(insertAt), moving.begin(), moving.end());
	CueEngine::Get().SetCues(rest);
}
