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

#include "graphics.hpp"
#include "cues.hpp"
#include "text.hpp"
#include "manager.hpp"
#include "cue-media.hpp"

#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <QDateTime>
#include <QTimer>
#include <QUuid>

#include <algorithm>
#include <set>

CueEngine &CueEngine::Get()
{
	static CueEngine instance;
	return instance;
}

static qint64 NowMs()
{
	return QDateTime::currentMSecsSinceEpoch();
}

static QString Clock(qint64 ms)
{
	if (ms < 0)
		ms = 0;
	const qint64 s = ms / 1000;
	return QString("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QChar('0'));
}

CueEngine::CueEngine()
{
	ticker.setInterval(250);
	connect(&ticker, &QTimer::timeout, this, &CueEngine::Tick);
	stepTimer.setSingleShot(true);
	connect(&stepTimer, &QTimer::timeout, this, [this]() {
		auto fn = std::move(stepFn);
		stepFn = nullptr;
		if (fn)
			fn();
	});
	Manager &m = Manager::Get();
	/* Une autre scène choisie en Aperçu : la cue n'est plus armée. */
	connect(&m, &Manager::previewChanged, this, [this]() {
		if (arming || armedId.empty())
			return;
		const Cue *cue = Find(armedId);
		OBSSource preview = Manager::Get().PreviewScene();
		const char *uuid = preview ? obs_source_get_uuid(preview) : nullptr;
		/* Cue qui commence par un média : l'Aperçu n'est pas le sien. */
		if (cue && !cue->steps.empty() && cue->steps.front().type != CueStepScene)
			return;
		if (!cue || cue->steps.empty() || !uuid || cue->steps.front().scene != uuid)
			Disarm();
	});
	/* Transition / Cut (boutons, raccourcis, Companion) : une cue armée
	 * démarre ; une cue en cours s'arrête et la prise normale a lieu. */
	m.takeInterceptor = [this](bool cut, obs_source_t *transition, int durationMs) {
		if (Running())
			Stop();
		if (!Manager::Get().CuesEnabled() || armedId.empty())
			return false;
		return Go(armedId, cut, transition, durationMs);
	};
	/* Une scène passée à l'antenne à la main pendant la cue l'arrête ; les
	 * changements d'Aperçu, eux, ne la touchent pas. */
	connect(&m, &Manager::userTake, this, [this]() {
		if (Running())
			Stop();
	});
}

void CueEngine::SetCues(const std::vector<Cue> &list)
{
	cues = list;
	CollectMedia();
	if (!armedId.empty() && !Find(armedId))
		armedId.clear();
	emit cuesChanged();
	emit stateChanged();
}

const Cue *CueEngine::Find(const std::string &id) const
{
	for (const auto &c : cues) {
		if (c.id == id)
			return &c;
	}
	return nullptr;
}

const Cue *CueEngine::FindByName(const std::string &name) const
{
	for (const auto &c : cues) {
		if (c.name == name)
			return &c;
	}
	return nullptr;
}

std::string CueEngine::NewId()
{
	return QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
}

void CueEngine::Arm(const std::string &id)
{
	const Cue *cue = Find(id);
	if (!cue)
		return;
	armedId = id;
	if (!cue->steps.empty() && cue->steps.front().type == CueStepScene) {
		OBSSourceAutoRelease first = obs_get_source_by_uuid(cue->steps.front().scene.c_str());
		if (first) {
			arming = true;
			Manager::Get().SetPreviewScene(first);
			arming = false;
		}
	}
	emit stateChanged();
}

void CueEngine::Disarm()
{
	if (armedId.empty())
		return;
	armedId.clear();
	emit stateChanged();
}

void CueEngine::Schedule(int ms, std::function<void()> fn)
{
	/* Une seule attente à la fois ; Stop l'annule (génération), Pause la
	 * fige. */
	const int gen = generation;
	stepFn = [this, gen, fn]() {
		if (gen == generation)
			fn();
	};
	if (paused) {
		pausedRemaining = std::max(0, ms);
		return;
	}
	stepTimer.start(std::max(0, ms));
}

bool CueEngine::Go(const std::string &id, bool cut, obs_source_t *transition, int durationMs)
{
	const Cue *cue = Find(id.empty() ? armedId : id);
	if (!cue || cue->steps.empty())
		return false;
	Stop();
	runningId = cue->id;
	runningStep = 0;
	firstCut = cut;
	firstTransition = transition ? OBSGetWeakRef(transition) : OBSWeakSource();
	firstDurationMs = durationMs;
	if (paused)
		SetPaused(false);
	cueMedia.clear();
	armedId.clear();
	obs_log(LOG_INFO, "cue « %s » lancée (%zu scène(s))", cue->name.c_str(), cue->steps.size());
	ticker.start();
	emit stateChanged();
	RunStep();
	return true;
}

void CueEngine::StartPhase(int value, int ms)
{
	phase = value;
	phaseStart = NowMs();
	phaseLength = ms;
	emit progressChanged();
}

void CueEngine::RunStep()
{
	const Cue *cue = Find(runningId);
	if (!cue || runningStep < 0 || size_t(runningStep) >= cue->steps.size()) {
		Finish();
		return;
	}
	const CueStep step = cue->steps[size_t(runningStep)];
	emit stateChanged();
	/* « À la fin de » un média (de la cue, ou d'une scène de la cue) :
	 * attend la fin de ce média (tout de suite s'il ne joue pas), puis
	 * le pré-délai. */
	if (runningStep > 0 && !step.afterMedia.empty() && WatchAfterMedia(step.afterMedia)) {
		obs_log(LOG_INFO, "cue : élément en attente de la fin d'un média");
		onMediaEnd = [this]() {
			RunStepNow();
		};
		StartPhase(PhaseMedia, 0);
		return;
	}
	RunStepNow();
}

/* Suivi du média attendu par « À la fin de ». Faux s'il ne joue pas. */
bool CueEngine::WatchAfterMedia(const std::string &key)
{
	const std::string sceneUuid = CueSceneFromMediaKey(key);
	if (!sceneUuid.empty()) {
		OBSSourceAutoRelease scene = obs_get_source_by_uuid(sceneUuid.c_str());
		if (!scene)
			return false;
		WatchMedia(scene);
	} else {
		if (!CueMedia::Playing(key))
			return false;
		WatchSource(CueMedia::SourceOf(key));
		/* Média de la cue lancé : OBS le démarre un peu plus tard (son
		 * état peut encore être « arrêté » juste après le lancement). On
		 * le suit sans attendre : le suivi (Tick) attend qu'il démarre
		 * puis qu'il se termine. */
		if (OBSGetStrongRef(media))
			return true;
		return false;
	}
	OBSSource src = OBSGetStrongRef(media);
	if (!src)
		return false;
	const obs_media_state state = obs_source_media_get_state(src);
	if (state == OBS_MEDIA_STATE_PLAYING || state == OBS_MEDIA_STATE_BUFFERING ||
	    state == OBS_MEDIA_STATE_OPENING || state == OBS_MEDIA_STATE_PAUSED)
		return true;
	mediaGeneration++;
	mediaEnded.Disconnect();
	mediaHeld = nullptr;
	media = nullptr;
	return false;
}

void CueEngine::RunStepNow()
{
	const Cue *cue = Find(runningId);
	if (!cue || runningStep < 0 || size_t(runningStep) >= cue->steps.size()) {
		Finish();
		return;
	}
	const CueStep step = cue->steps[size_t(runningStep)];
	StartPhase(PhasePreWait, step.preWaitMs);
	if (step.type != CueStepScene) {
		Schedule(step.preWaitMs, [this, step]() { RunMediaStep(step); });
		return;
	}
	Schedule(step.preWaitMs, [this, step]() {
		OBSSourceAutoRelease scene = obs_get_source_by_uuid(step.scene.c_str());
		int busyMs = 0;
		if (scene) {
			/* Première scène : transition de ce qui a lancé la cue
			 * (bouton Transition, transition rapide, lecture du dock). */
			const bool first = runningStep == 0;
			bool cut = first ? firstCut : step.transition == "cut";
			OBSSource transition;
			if (!cut)
				transition = first ? OBSGetStrongRef(firstTransition)
						   : Manager::FindTransition(step.transition);
			OBSSourceAutoRelease current = obs_frontend_get_current_transition();
			obs_source_t *used = transition ? transition.Get() : current.Get();
			if (used && obs_transition_fixed(used))
				cut = true;
			const int duration = first ? (firstDurationMs > 0 ? firstDurationMs : -1)
						   : (step.durationMs > 0 ? step.durationMs : -1);
			Manager::Get().TakeScene(scene, cut, transition, duration);
			if (!cut)
				busyMs = duration > 0 ? duration : obs_frontend_get_transition_duration();
		}
		/* Scène suivante sur GO : la cue attend l'opérateur, une fois la
		 * transition finie (post-délai et fin du média ne servent pas). */
		const Cue *current = Find(runningId);
		const bool nextWaitsGo = current && size_t(runningStep + 1) < current->steps.size() &&
					 current->steps[size_t(runningStep + 1)].waitGo;
		if (nextWaitsGo) {
			const int settle = busyMs > 0 ? busyMs + 60 : 0;
			StartPhase(PhaseOnAir, settle);
			Schedule(settle, [this]() {
				StartPhase(PhaseWaitGo, 0);
				emit stateChanged();
			});
			return;
		}

		/* L'étape suivante attend au moins la fin de la transition : une
		 * transition ne peut pas en interrompre une autre. */
		const int wait = std::max(step.postWaitMs, busyMs > 0 ? busyMs + 60 : 0);
		StartPhase(PhasePostWait, wait);
		Schedule(wait, [this]() { Advance(); });
	});
}

/* Élément média (lecture) ou Stop / Fondu, puis la suite comme pour une
 * scène : sur GO, à la fin du média, ou après le post-délai. */
void CueEngine::RunMediaStep(const CueStep &step)
{
	if (step.type == CueStepMedia) {
		CueMedia::Play(step.media);
		if (std::find(cueMedia.begin(), cueMedia.end(), step.media) == cueMedia.end())
			cueMedia.push_back(step.media);
	} else if (step.media.empty()) {
		obs_log(LOG_INFO, "cue : fondu de sortie de tous les médias");
		CueMedia::FadeOutAll(step.fadeMs);
	} else {
		CueMedia::FadeOut(step.media, step.fadeMs);
	}
	const Cue *current = Find(runningId);
	const bool nextWaitsGo = current && size_t(runningStep + 1) < current->steps.size() &&
				 current->steps[size_t(runningStep + 1)].waitGo;
	if (nextWaitsGo) {
		StartPhase(PhaseWaitGo, 0);
		emit stateChanged();
		return;
	}

	StartPhase(PhasePostWait, step.postWaitMs);
	Schedule(step.postWaitMs, [this]() { Advance(); });
}

bool CueEngine::GoNext()
{
	/* En pause : GO reprend (comme le bouton Play). */
	if (paused) {
		SetPaused(false);
		return true;
	}
	if (WaitingGo()) {
		obs_log(LOG_INFO, "cue : GO");
		Advance();
		return true;
	}
	if (Running())
		return false;
	if (!armedId.empty()) {
		const std::string launched = armedId;
		if (!Go(launched, false))
			return false;
		/* Comme une liste de cues : la suivante est prête pour le GO
		 * suivant. */
		for (size_t i = 0; i + 1 < cues.size(); i++) {
			if (cues[i].id == launched) {
				Arm(cues[i + 1].id);
				break;
			}
		}
		return true;
	}
	if (!cues.empty()) {
		Arm(cues.front().id);
		return true;
	}
	return false;
}

void CueEngine::Advance()
{
	onMediaEnd = nullptr;
	mediaGeneration++;
	mediaEnded.Disconnect();
	mediaHeld = nullptr;
	media = nullptr;
	runningStep++;
	RunStep();
}

/* Fin du média signalée par OBS (thread du média) : traitée sur le thread de
 * l'interface. Le suivi toutes les 250 ms (Tick) reste en secours. */
void CueEngine::MediaEndedSignal(void *param, calldata_t *)
{
	auto *engine = static_cast<CueEngine *>(param);
	const int gen = engine->mediaGeneration.load();
	QMetaObject::invokeMethod(engine, [engine, gen]() { engine->OnMediaEnded(gen); }, Qt::QueuedConnection);
}

void CueEngine::OnMediaEnded(int gen)
{
	if (gen != mediaGeneration.load() || !Running() || phase != PhaseMedia)
		return;
	obs_log(LOG_INFO, "cue : fin du média");
	MediaDone();
}

/* Fin du média suivi : élément suivant, ou l'élément qui l'attendait. */
void CueEngine::MediaDone()
{
	if (onMediaEnd) {
		auto fn = std::move(onMediaEnd);
		onMediaEnd = nullptr;
		mediaGeneration++;
		mediaEnded.Disconnect();
		mediaHeld = nullptr;
		media = nullptr;
		fn();
		return;
	}
	Advance();
}

/* Média le plus long de la scène (éléments visibles, groupes compris), dans
 * la scène de chaque destination : un média placé seulement dans une
 * destination supplémentaire est trouvé aussi. */
void CueEngine::WatchMedia(obs_source_t *scene)
{
	mediaGeneration++;
	mediaEnded.Disconnect();
	mediaHeld = nullptr;
	media = nullptr;
	mediaStarted = false;
	struct Search {
		OBSSource best;
		int64_t duration = -1;
	} search;
	auto visit = [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
		auto *found = static_cast<Search *>(param);
		if (!obs_sceneitem_visible(item))
			return true;
		obs_source_t *src = obs_sceneitem_get_source(item);
		if (obs_sceneitem_is_group(item)) {
			obs_scene_enum_items(
				obs_sceneitem_group_get_scene(item),
				[](obs_scene_t *, obs_sceneitem_t *child, void *p) {
					auto *f = static_cast<Search *>(p);
					obs_source_t *c = obs_sceneitem_get_source(child);
					if (obs_sceneitem_visible(child) &&
					    (obs_source_get_output_flags(c) & OBS_SOURCE_CONTROLLABLE_MEDIA)) {
						const int64_t d = obs_source_media_get_duration(c);
						if (d > f->duration || !f->best) {
							f->best = c;
							f->duration = d;
						}
					}
					return true;
				},
				found);
			return true;
		}
		if (obs_source_get_output_flags(src) & OBS_SOURCE_CONTROLLABLE_MEDIA) {
			const int64_t d = obs_source_media_get_duration(src);
			if (d > found->duration || !found->best) {
				found->best = src;
				found->duration = d;
			}
		}
		return true;
	};
	std::vector<OBSSource> scenes{OBSSource(scene)};
	for (Destination *d : Manager::Get().Destinations()) {
		if (d->Locked())
			continue;
		if (OBSSource linked = d->LinkedScene(scene); linked && linked.Get() != scene)
			scenes.push_back(linked);
	}
	for (auto &sc : scenes) {
		if (obs_scene_t *s = obs_scene_from_source(sc))
			obs_scene_enum_items(s, visit, &search);
	}
	if (!search.best)
		return;
	WatchSource(search.best);
}

void CueEngine::WatchSource(obs_source_t *source)
{
	mediaGeneration++;
	mediaEnded.Disconnect();
	mediaHeld = nullptr;
	media = nullptr;
	mediaStarted = false;
	if (!source)
		return;
	media = OBSGetWeakRef(source);
	mediaHeld = source;
	mediaEnded.Connect(obs_source_get_signal_handler(source), "media_ended", MediaEndedSignal, this);
	/* Déjà en lecture (média partagé avec une autre scène, média de cue
	 * qui vient de partir) : compte comme démarré. */
	const obs_media_state state = obs_source_media_get_state(source);
	mediaStarted = state == OBS_MEDIA_STATE_PLAYING || state == OBS_MEDIA_STATE_BUFFERING;
}

void CueEngine::Tick()
{
	if (!Running())
		return;
	if (paused) {
		emit progressChanged();
		return;
	}
	if (phase == PhaseMedia) {
		OBSSource src = OBSGetStrongRef(media);
		if (!src) {
			MediaDone();
			return;
		}
		const obs_media_state state = obs_source_media_get_state(src);
		if (state == OBS_MEDIA_STATE_PLAYING || state == OBS_MEDIA_STATE_PAUSED ||
		    state == OBS_MEDIA_STATE_BUFFERING || state == OBS_MEDIA_STATE_OPENING)
			mediaStarted = true;
		const bool finished = state == OBS_MEDIA_STATE_ENDED || state == OBS_MEDIA_STATE_STOPPED ||
				      state == OBS_MEDIA_STATE_ERROR;
		/* Un média qui ne démarre jamais (déjà fini, pas de redémarrage)
		 * ne bloque pas la cue plus de 5 s. */
		if ((finished && mediaStarted) || (!mediaStarted && NowMs() - phaseStart > 5000)) {
			MediaDone();
			return;
		}
	}
	emit progressChanged();
}

const char *CueEngine::PhaseName() const
{
	if (!Running())
		return "";
	switch (phase) {
	case PhasePreWait:
		return "pre_wait";
	case PhasePostWait:
		return "post_wait";
	case PhaseMedia:
		return "media";
	case PhaseWaitGo:
		return "wait_go";
	default:
		return "";
	}
}

qint64 CueEngine::RemainingMs() const
{
	if (!Running())
		return 0;
	if (phase == PhaseMedia) {
		int64_t t = 0, d = 0;
		return MediaTimes(t, d) ? std::max<int64_t>(0, d - t) : 0;
	}
	const qint64 now = paused ? pausedAt : NowMs();
	return std::max<qint64>(0, phaseLength - (now - phaseStart));
}

bool CueEngine::MediaTimes(int64_t &time, int64_t &duration) const
{
	OBSSource src = phase == PhaseMedia ? OBSGetStrongRef(media) : OBSSource();
	if (!src)
		return false;
	time = obs_source_media_get_time(src);
	duration = obs_source_media_get_duration(src);
	return true;
}

QString CueEngine::StatusText() const
{
	if (!Running())
		return QString();
	if (paused)
		return QString("⏸ %1").arg(Tr("MDS.CuePausedShort"));
	const qint64 elapsed = NowMs() - phaseStart;
	switch (phase) {
	case PhasePreWait:
		return QString("⏱ %1").arg(Clock(phaseLength - elapsed + 999));
	case PhasePostWait:
		return QString("● %1").arg(Clock(phaseLength - elapsed + 999));
	case PhaseWaitGo:
		return QString("⏸ %1").arg(Tr("MDS.CueWaitGo"));
	case PhaseMedia: {
		OBSSource src = OBSGetStrongRef(media);
		if (!src)
			return QString();
		const int64_t t = obs_source_media_get_time(src);
		const int64_t d = obs_source_media_get_duration(src);
		return QString("▶ %1 / %2").arg(Clock(t)).arg(Clock(d));
	}
	default:
		return QString();
	}
}

void CueEngine::Finish()
{
	runningId.clear();
	runningStep = -1;
	phase = PhaseNone;
	mediaGeneration++;
	mediaEnded.Disconnect();
	mediaHeld = nullptr;
	media = nullptr;
	onMediaEnd = nullptr;
	stepFn = nullptr;
	stepTimer.stop();
	if (!paused)
		ticker.stop();
	/* Fin de cue : la dernière scène reste à l'antenne et l'Aperçu ne change
	 * pas ; la suite (par exemple un fond) est à l'opérateur, ou dans la cue
	 * elle-même. */
	emit stateChanged();
}

void CueEngine::StopCue()
{
	const bool any = Running() || std::any_of(cueMedia.begin(), cueMedia.end(),
						  [](const std::string &id) { return CueMedia::Playing(id); });
	if (!any)
		return;
	if (paused)
		SetPaused(false);
	Stop();
	obs_log(LOG_INFO, "Stop : cue arrêtée, ses médias en fondu de sortie");
	for (const std::string &id : cueMedia)
		CueMedia::FadeOut(id);
	cueMedia.clear();
}

bool CueEngine::CanPause() const
{
	if (paused || Running())
		return true;
	return std::any_of(cueMedia.begin(), cueMedia.end(),
			   [](const std::string &id) { return CueMedia::Playing(id); });
}

void CueEngine::SetPaused(bool value)
{
	if (value == paused)
		return;
	if (value && !CanPause())
		return;
	paused = value;
	if (paused) {
		pausedAt = NowMs();
		pausedRemaining = -1;
		if (stepTimer.isActive()) {
			pausedRemaining = std::max(0, stepTimer.remainingTime());
			stepTimer.stop();
		}
		ticker.start();
	} else {
		/* Les attentes reprennent où elles en étaient. */
		phaseStart += NowMs() - pausedAt;
		if (pausedRemaining >= 0 && stepFn)
			stepTimer.start(pausedRemaining);
		pausedRemaining = -1;
		if (!Running())
			ticker.stop();
	}
	for (const std::string &id : cueMedia)
		CueMedia::SetPaused(id, paused);
	obs_log(LOG_INFO, "cue : %s", paused ? "pause" : "reprise");
	emit stateChanged();
	emit progressChanged();
}

void CueEngine::StopAll()
{
	Stop();
	obs_log(LOG_INFO, "tout arrêter : cue arrêtée, médias en fondu de sortie");
	CueMedia::FadeOutAll();
	cueMedia.clear();
}

void CueEngine::CollectMedia()
{
	std::set<std::string> used;
	for (const auto &c : cues) {
		for (const auto &st : c.steps) {
			if (st.type == CueStepMedia)
				used.insert(st.media);
		}
	}
	for (const auto &m : CueMedia::All()) {
		if (!used.count(m.id))
			CueMedia::Remove(m.id);
	}
}

void CueEngine::Stop()
{
	generation++;
	stepFn = nullptr;
	stepTimer.stop();
	onMediaEnd = nullptr;
	if (paused) {
		paused = false;
		pausedRemaining = -1;
		for (const std::string &id : cueMedia)
			CueMedia::SetPaused(id, false);
		emit stateChanged();
	}
	mediaGeneration++;
	mediaEnded.Disconnect();
	mediaHeld = nullptr;
	phase = PhaseNone;
	media = nullptr;
	ticker.stop();
	if (runningId.empty())
		return;
	runningId.clear();
	runningStep = -1;
	emit stateChanged();
}

void CueEngine::Save(obs_data_t *data) const
{
	OBSDataArrayAutoRelease list = obs_data_array_create();
	for (const auto &c : cues) {
		OBSDataAutoRelease item = obs_data_create();
		obs_data_set_string(item, "id", c.id.c_str());
		obs_data_set_string(item, "name", c.name.c_str());
		OBSDataArrayAutoRelease steps = obs_data_array_create();
		for (const auto &s : c.steps) {
			OBSDataAutoRelease st = obs_data_create();
			obs_data_set_int(st, "type", s.type);
			obs_data_set_string(st, "media", s.media.c_str());
			obs_data_set_int(st, "fade", s.fadeMs);
			obs_data_set_string(st, "scene", s.scene.c_str());
			obs_data_set_int(st, "pre_wait", s.preWaitMs);
			obs_data_set_int(st, "post_wait", s.postWaitMs);
			obs_data_set_string(st, "transition", s.transition.c_str());
			obs_data_set_int(st, "duration", s.durationMs);
			obs_data_set_bool(st, "next_on_media_end", s.nextOnMediaEnd);
			obs_data_set_string(st, "after_media", s.afterMedia.c_str());
			obs_data_set_bool(st, "wait_go", s.waitGo);
			obs_data_array_push_back(steps, st);
		}
		obs_data_set_array(item, "steps", steps);
		obs_data_array_push_back(list, item);
	}
	obs_data_set_array(data, "cues", list);
	CueMedia::Save(data);
	Graphics::Save(data);
}

void CueEngine::Load(obs_data_t *data)
{
	Stop();
	cues.clear();
	armedId.clear();
	CueMedia::Load(data);
	Graphics::Load(data);
	OBSDataArrayAutoRelease list = obs_data_get_array(data, "cues");
	for (size_t i = 0; i < obs_data_array_count(list); i++) {
		OBSDataAutoRelease item = obs_data_array_item(list, i);
		Cue c;
		c.id = obs_data_get_string(item, "id");
		if (c.id.empty())
			c.id = NewId();
		c.name = obs_data_get_string(item, "name");
		OBSDataArrayAutoRelease steps = obs_data_get_array(item, "steps");
		for (size_t k = 0; k < obs_data_array_count(steps); k++) {
			OBSDataAutoRelease st = obs_data_array_item(steps, k);
			CueStep s;
			/* Shows d'avant la 1.5.0 : pas de type, ce sont des
			 * changements de scène. */
			s.type = int(obs_data_get_int(st, "type"));
			s.media = obs_data_get_string(st, "media");
			obs_data_set_default_int(st, "fade", -1);
			s.fadeMs = int(obs_data_get_int(st, "fade"));
			s.scene = obs_data_get_string(st, "scene");
			s.preWaitMs = int(obs_data_get_int(st, "pre_wait"));
			s.postWaitMs = int(obs_data_get_int(st, "post_wait"));
			s.transition = obs_data_get_string(st, "transition");
			s.durationMs = int(obs_data_get_int(st, "duration"));
			s.nextOnMediaEnd = obs_data_get_bool(st, "next_on_media_end");
			s.afterMedia = obs_data_get_string(st, "after_media");
			s.waitGo = obs_data_get_bool(st, "wait_go");
			c.steps.push_back(s);
		}
		ConvertMediaEnd(c);
		cues.push_back(c);
	}
	emit cuesChanged();
	emit stateChanged();
}

/* Shows d'avant : « Ensuite → À la fin du média » devient « À la fin de
 * [ce média] » sur l'élément suivant (le post-délai, qui ne servait pas,
 * est remis à zéro). */
void CueEngine::ConvertMediaEnd(Cue &cue)
{
	for (size_t i = 0; i < cue.steps.size(); i++) {
		CueStep &step = cue.steps[i];
		if (!step.nextOnMediaEnd)
			continue;
		step.nextOnMediaEnd = false;
		if (i + 1 >= cue.steps.size())
			continue;
		CueStep &next = cue.steps[i + 1];
		if (next.waitGo || !next.afterMedia.empty())
			continue;
		if (step.type == CueStepMedia && !step.media.empty())
			next.afterMedia = step.media;
		else if (step.type == CueStepScene && !step.scene.empty())
			next.afterMedia = CueSceneMediaKey(step.scene);
		else
			continue;
		step.postWaitMs = 0;
		obs_log(LOG_INFO, "cue « %s » : « fin du média » converti en « À la fin de » (élément %zu)",
			cue.name.c_str(), i + 2);
	}
}

void CueEngine::Reset()
{
	Stop();
	CueMedia::Reset();
	Graphics::Reset();
	cues.clear();
	armedId.clear();
	emit cuesChanged();
	emit stateChanged();
}
