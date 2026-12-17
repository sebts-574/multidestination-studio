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

#include "audio-routing.hpp"
#include "cue-media.hpp"
#include "dock-style.hpp"
#include "audio-output.hpp"
#include "plugin-support.h"
#include "text.hpp"
#include "theme.hpp"

#include <obs.hpp>
#include <media-io/audio-resampler.h>

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStringList>
#include <QSlider>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <atomic>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace AudioRouting {

namespace {

constexpr const char *ROUTES_KEY = "mds_audio_routes";

struct Spec {
	std::string device;
	std::string deviceName;
	int channel = 0; /* premier canal de la paire, depuis 0 */
	bool mono = false;
	int pan = 0; /* -100 (gauche) … 100 (droite), en mono */
	bool operator==(const Spec &o) const { return device == o.device && channel == o.channel; }
};

std::vector<Spec> ReadRoutes(obs_source_t *source)
{
	std::vector<Spec> list;
	OBSDataAutoRelease priv = obs_source_get_private_settings(source);
	OBSDataArrayAutoRelease arr = obs_data_get_array(priv, ROUTES_KEY);
	for (size_t i = 0; arr && i < obs_data_array_count(arr); i++) {
		OBSDataAutoRelease item = obs_data_array_item(arr, i);
		Spec s;
		s.device = obs_data_get_string(item, "device");
		s.deviceName = obs_data_get_string(item, "name");
		s.channel = int(obs_data_get_int(item, "channel"));
		s.mono = obs_data_get_bool(item, "mono");
		s.pan = std::clamp(int(obs_data_get_int(item, "pan")), -100, 100);
		if (!s.device.empty() && std::find(list.begin(), list.end(), s) == list.end())
			list.push_back(s);
	}
	return list;
}

void WriteRoutes(obs_source_t *source, const std::vector<Spec> &list)
{
	OBSDataAutoRelease priv = obs_source_get_private_settings(source);
	OBSDataArrayAutoRelease arr = obs_data_array_create();
	for (const Spec &s : list) {
		OBSDataAutoRelease item = obs_data_create();
		obs_data_set_string(item, "device", s.device.c_str());
		obs_data_set_string(item, "name", s.deviceName.c_str());
		obs_data_set_int(item, "channel", s.channel);
		obs_data_set_bool(item, "mono", s.mono);
		obs_data_set_int(item, "pan", s.pan);
		obs_data_array_push_back(arr, item);
	}
	obs_data_set_array(priv, ROUTES_KEY, arr);
}

QString PairLabel(int first, uint32_t channels)
{
	if (uint32_t(first + 1) < channels)
		return QString("%1-%2").arg(first + 1).arg(first + 2);
	return QString::number(first + 1);
}

/* ------------------------------------------------------------------ */
/* Moteur : une source vers une paire de canaux d'une sortie            */
/* ------------------------------------------------------------------ */

/* Gains de fondu (médias des cues), lus par le fil audio. */
std::mutex fadeMutex;
std::map<obs_source_t *, float> fadeGains;

float FadeGainOf(obs_source_t *source)
{
	std::lock_guard<std::mutex> lock(fadeMutex);
	auto it = fadeGains.find(source);
	return it == fadeGains.end() ? 1.0f : it->second;
}

class Route {
public:
	Route(obs_source_t *source, const Spec &spec) : weak(OBSGetWeakRef(source)), channel(spec.channel)
	{
		Configure(spec);
		stream = AudioOutput::Open(spec.device, [this](float *out, uint32_t frames, uint32_t channels) {
			Pull(out, frames, channels);
		});
		if (!stream)
			return;
		rate = stream->SampleRate();
		struct obs_audio_info oai = {};
		if (!obs_get_audio_info(&oai))
			return;
		struct resample_info src = {};
		src.samples_per_sec = oai.samples_per_sec;
		src.format = AUDIO_FORMAT_FLOAT_PLANAR;
		src.speakers = oai.speakers;
		struct resample_info dst = {};
		dst.samples_per_sec = rate;
		dst.format = AUDIO_FORMAT_FLOAT;
		dst.speakers = SPEAKERS_STEREO;
		resampler = audio_resampler_create(&dst, &src);
		if (!resampler)
			return;
		obs_source_add_audio_capture_callback(source, Capture, this);
		attached = true;
	}

	~Route()
	{
		if (attached) {
			OBSSource source = OBSGetStrongRef(weak);
			if (source)
				obs_source_remove_audio_capture_callback(source, Capture, this);
		}
		stream.reset();
		if (resampler)
			audio_resampler_destroy(resampler);
	}

	bool Ok() const { return attached; }

	/* Mono et panoramique (modifiables sans rouvrir la sortie). */
	void Configure(const Spec &spec)
	{
		const float p = float(spec.pan) / 100.0f;
		mono = spec.mono;
		gainLeft = spec.mono ? std::min(1.0f, 1.0f - p) : 1.0f;
		gainRight = spec.mono ? std::min(1.0f, 1.0f + p) : 1.0f;
	}

private:
	static void Capture(void *param, obs_source_t *source, const struct audio_data *data, bool muted)
	{
		auto *self = static_cast<Route *>(param);
		uint8_t *out[MAX_AV_PLANES] = {};
		uint32_t frames = 0;
		uint64_t offset = 0;
		if (!audio_resampler_resample(self->resampler, out, &frames, &offset,
					      reinterpret_cast<const uint8_t *const *>(data->data), data->frames) ||
		    !out[0])
			return;
		/* Volume et sourdine du mélangeur (le son reçu est avant volume). */
		const float volume = muted ? 0.0f : obs_source_get_volume(source) * FadeGainOf(source);
		const auto *samples = reinterpret_cast<const float *>(out[0]);
		std::lock_guard<std::mutex> lock(self->mutex);
		for (uint32_t i = 0; i < frames * 2; i++)
			self->buffer.push_back(samples[i] * volume);
		/* Pas plus de 250 ms d'avance : on revient à 50 ms. */
		const size_t maxSamples = size_t(self->rate) / 4 * 2;
		if (self->buffer.size() > maxSamples) {
			const size_t keep = size_t(self->rate) / 20 * 2;
			self->buffer.erase(self->buffer.begin(), self->buffer.end() - keep);
		}
	}

	void Pull(float *out, uint32_t frames, uint32_t channels)
	{
		std::lock_guard<std::mutex> lock(mutex);
		const uint32_t left = uint32_t(channel);
		const uint32_t right = left + 1;
		for (uint32_t f = 0; f < frames; f++) {
			if (buffer.size() < 2)
				break;
			const float l = buffer.front();
			buffer.pop_front();
			const float r = buffer.front();
			buffer.pop_front();
			const float m = 0.5f * (l + r);
			const float outL = (mono.load() ? m : l) * gainLeft.load();
			const float outR = (mono.load() ? m : r) * gainRight.load();
			if (right < channels) {
				out[f * channels + left] += outL;
				out[f * channels + right] += outR;
			} else if (left < channels) {
				out[f * channels + left] += 0.5f * (outL + outR);
			}
		}
	}

	OBSWeakSource weak;
	int channel = 0;
	std::unique_ptr<AudioOutput::Stream> stream;
	audio_resampler_t *resampler = nullptr;
	uint32_t rate = 48000;
	std::mutex mutex;
	std::deque<float> buffer;
	bool attached = false;
	std::atomic<bool> mono{false};
	std::atomic<float> gainLeft{1.0f};
	std::atomic<float> gainRight{1.0f};
};

std::map<std::string, std::unique_ptr<Route>> routes;
std::map<std::string, qint64> failedAt;
QTimer *timer = nullptr;

std::string KeyOf(obs_source_t *source, const Spec &s)
{
	return std::string(obs_source_get_uuid(source)) + "|" + s.device + "|" + std::to_string(s.channel);
}

struct Wanted {
	OBSSource source;
	Spec spec;
};

std::vector<OBSSource> AudioSources()
{
	std::vector<OBSSource> list;
	obs_enum_sources(
		[](void *param, obs_source_t *source) {
			if ((obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO) != 0)
				static_cast<std::vector<OBSSource> *>(param)->emplace_back(source);
			return true;
		},
		&list);
	/* Médias des cues (sources privées). */
	for (const OBSSource &m : CueMedia::Sources()) {
		if (m && (obs_source_get_output_flags(m) & OBS_SOURCE_AUDIO) != 0)
			list.push_back(m);
	}
	std::sort(list.begin(), list.end(), [](const OBSSource &a, const OBSSource &b) {
		return QString::fromUtf8(obs_source_get_name(a))
			       .compare(QString::fromUtf8(obs_source_get_name(b)), Qt::CaseInsensitive) < 0;
	});
	return list;
}

void Reconcile()
{
	if (!AudioOutput::Supported())
		return;
	std::map<std::string, Wanted> wanted;
	for (const OBSSource &source : AudioSources()) {
		for (const Spec &s : ReadRoutes(source))
			wanted[KeyOf(source, s)] = Wanted{source, s};
	}
	for (auto it = routes.begin(); it != routes.end();) {
		if (!wanted.count(it->first))
			it = routes.erase(it);
		else
			++it;
	}
	const qint64 now = QDateTime::currentMSecsSinceEpoch();
	for (auto &[key, w] : wanted) {
		if (auto r = routes.find(key); r != routes.end()) {
			r->second->Configure(w.spec);
			continue;
		}
		/* Sortie absente ou refusée : nouvel essai toutes les 5 s. */
		auto f = failedAt.find(key);
		if (f != failedAt.end() && now - f->second < 5000)
			continue;
		auto route = std::make_unique<Route>(w.source, w.spec);
		if (route->Ok()) {
			routes[key] = std::move(route);
			failedAt.erase(key);
		} else {
			if (f == failedAt.end())
				obs_log(LOG_WARNING, "sortie audio indisponible pour « %s » : %s",
					obs_source_get_name(w.source), w.spec.deviceName.c_str());
			failedAt[key] = now;
		}
	}
}

/* ------------------------------------------------------------------ */
/* Fenêtre des sorties d'une source                                     */
/* ------------------------------------------------------------------ */

class SourceDialog : public QDialog {
public:
	SourceDialog(QWidget *parent, obs_source_t *src) : QDialog(parent), source(src)
	{
		Theme::Apply(this);
		setWindowTitle(Tr("MDS.AudioOutTitle").arg(QString::fromUtf8(obs_source_get_name(src))));
		devices = AudioOutput::Devices();
		auto *root = new QVBoxLayout(this);
		auto *hint = new QLabel(
			AudioOutput::Supported() ? Tr("MDS.AudioOutHint") : Tr("MDS.AudioOutUnsupported"), this);
		hint->setWordWrap(true);
		root->addWidget(hint);
		rowsBox = new QVBoxLayout();
		root->addLayout(rowsBox);
		auto *add = new QPushButton(Tr("MDS.AudioOutAdd"), this);
		add->setEnabled(AudioOutput::Supported());
		connect(add, &QPushButton::clicked, this, [this]() {
			if (devices.empty()) {
				AddRow(Spec());
				return;
			}
			Spec s;
			s.device = devices.front().id;
			s.deviceName = devices.front().name;
			AddRow(s);
			Apply();
		});
		root->addWidget(add, 0, Qt::AlignLeft);
		auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
		connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
			Apply();
			accept();
		});
		connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
		root->addWidget(buttons);
		/* Les changements s'entendent tout de suite ; Annuler (ou fermer
		 * la fenêtre) remet les réglages d'avant. */
		original = ReadRoutes(source);
		for (const Spec &s : original)
			AddRow(s);
		loading = false;
		setMinimumWidth(520);
	}

	void reject() override
	{
		WriteRoutes(source, original);
		Reconcile();
		QDialog::reject();
	}

protected:
	bool eventFilter(QObject *obj, QEvent *event) override
	{
		if (event->type() == QEvent::MouseButtonDblClick) {
			if (auto *slider = qobject_cast<QSlider *>(obj)) {
				slider->setValue(0);
				return true;
			}
		}
		return QDialog::eventFilter(obj, event);
	}

private:
	struct Row {
		QWidget *widget;
		QComboBox *device;
		QComboBox *pair;
		QCheckBox *mono;
		QSlider *pan;
	};

	uint32_t ChannelsOf(const std::string &id) const
	{
		for (const auto &d : devices) {
			if (d.id == id)
				return d.channels;
		}
		return 2;
	}

	void FillPairs(QComboBox *pair, uint32_t channels, int current)
	{
		const QSignalBlocker block(pair);
		pair->clear();
		for (uint32_t c = 0; c < std::max<uint32_t>(1, channels); c += 2)
			pair->addItem(Tr("MDS.AudioOutChannels").arg(PairLabel(int(c), channels)), int(c));
		const int index = pair->findData(current);
		pair->setCurrentIndex(index >= 0 ? index : 0);
	}

	void AddRow(const Spec &spec)
	{
		auto *w = new QWidget(this);
		auto *h = new QHBoxLayout(w);
		h->setContentsMargins(0, 0, 0, 0);
		auto *device = new QComboBox(w);
		for (const auto &d : devices)
			device->addItem(QString::fromStdString(d.name), QString::fromStdString(d.id));
		if (!spec.device.empty() && device->findData(QString::fromStdString(spec.device)) < 0)
			device->addItem(Tr("MDS.AudioOutMissing").arg(QString::fromStdString(spec.deviceName)),
					QString::fromStdString(spec.device));
		if (device->count() == 0)
			device->addItem(Tr("MDS.AudioOutNone"), QString());
		const int di = device->findData(QString::fromStdString(spec.device));
		device->setCurrentIndex(di >= 0 ? di : 0);
		auto *pair = new QComboBox(w);
		FillPairs(pair, ChannelsOf(device->currentData().toString().toStdString()), spec.channel);
		connect(device, &QComboBox::currentIndexChanged, this, [this, device, pair]() {
			FillPairs(pair, ChannelsOf(device->currentData().toString().toStdString()),
				  pair->currentData().toInt());
			Apply();
		});
		connect(pair, &QComboBox::currentIndexChanged, this, [this]() { Apply(); });
		auto *mono = new QCheckBox(Tr("MDS.AudioOutMono"), w);
		mono->setChecked(spec.mono);
		auto *panLabel = new QLabel(Tr("MDS.AudioOutPan"), w);
		auto *pan = new QSlider(Qt::Horizontal, w);
		pan->setRange(-100, 100);
		pan->setValue(spec.pan);
		pan->setFixedWidth(110);
		pan->setToolTip(Tr("MDS.AudioOutPanTip"));
		pan->setEnabled(spec.mono);
		panLabel->setEnabled(spec.mono);
		connect(mono, &QCheckBox::toggled, pan, &QWidget::setEnabled);
		connect(mono, &QCheckBox::toggled, panLabel, &QWidget::setEnabled);
		connect(mono, &QCheckBox::toggled, this, [this]() { Apply(); });
		connect(pan, &QSlider::valueChanged, this, [this]() { Apply(); });
		/* Double-clic : retour au centre. */
		pan->installEventFilter(this);
		auto *remove = new QPushButton(Tr("MDS.AudioOutRemove"), w);
		h->addWidget(device, 1);
		h->addWidget(pair);
		h->addWidget(mono);
		h->addWidget(panLabel);
		h->addWidget(pan);
		h->addWidget(remove);
		rowsBox->addWidget(w);
		rows.push_back(Row{w, device, pair, mono, pan});
		connect(remove, &QPushButton::clicked, this, [this, w]() {
			rows.erase(std::remove_if(rows.begin(), rows.end(),
						  [w](const Row &r) { return r.widget == w; }),
				   rows.end());
			w->deleteLater();
			Apply();
		});
	}

	void Apply()
	{
		if (loading)
			return;
		std::vector<Spec> list;
		for (const Row &r : rows) {
			Spec s;
			s.device = r.device->currentData().toString().toStdString();
			if (s.device.empty())
				continue;
			s.deviceName = r.device->currentText().toStdString();
			for (const auto &d : devices) {
				if (d.id == s.device)
					s.deviceName = d.name;
			}
			s.channel = r.pair->currentData().toInt();
			s.mono = r.mono->isChecked();
			s.pan = r.pan->value();
			if (std::find(list.begin(), list.end(), s) == list.end())
				list.push_back(s);
		}
		WriteRoutes(source, list);
		Reconcile();
	}

	obs_source_t *source;
	std::vector<AudioOutput::Device> devices;
	QVBoxLayout *rowsBox = nullptr;
	std::vector<Row> rows;
	std::vector<Spec> original;
	bool loading = true;
};

} // namespace

void Start()
{
	if (timer)
		return;
	timer = new QTimer();
	timer->setInterval(1000);
	QObject::connect(timer, &QTimer::timeout, []() { Reconcile(); });
	timer->start();
}

QString Summary(obs_source_t *source)
{
	QStringList parts;
	if (source) {
		for (const Spec &spec : ReadRoutes(source))
			parts << QString("%1 · %2-%3")
					 .arg(QString::fromStdString(spec.deviceName))
					 .arg(spec.channel + 1)
					 .arg(spec.channel + 2);
	}
	return parts.isEmpty() ? Tr("MDS.CueAudioNone") : parts.join(", ");
}

void SetFadeGain(obs_source_t *source, float gain)
{
	if (!source)
		return;
	std::lock_guard<std::mutex> lock(fadeMutex);
	if (gain >= 0.999f)
		fadeGains.erase(source);
	else
		fadeGains[source] = std::max(0.0f, gain);
}

void Stop()
{
	delete timer;
	timer = nullptr;
	routes.clear();
	failedAt.clear();
}

void OnReset()
{
	routes.clear();
	failedAt.clear();
}

bool HasRoutes(obs_source_t *source)
{
	return source && !ReadRoutes(source).empty();
}

void EditSource(QWidget *parent, obs_source_t *source)
{
	if (!source || !(obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO))
		return;
	SourceDialog dialog(parent, source);
	dialog.exec();
}

void ShowGrid(QWidget *parent)
{
	QDialog dialog(parent);
	Theme::Apply(&dialog);
	dialog.setWindowTitle(Tr("MDS.AudioGridTitle"));
	auto *root = new QVBoxLayout(&dialog);
	const std::vector<AudioOutput::Device> devices = AudioOutput::Devices();
	const std::vector<OBSSource> sources = AudioSources();
	auto *hint = new QLabel(!AudioOutput::Supported() ? Tr("MDS.AudioOutUnsupported")
				: sources.empty()         ? Tr("MDS.AudioGridNoSources")
				: devices.empty()         ? Tr("MDS.AudioOutNone")
							  : Tr("MDS.AudioGridHint"),
				&dialog);
	hint->setWordWrap(true);
	root->addWidget(hint);

	struct Column {
		std::string device;
		std::string name;
		int channel;
	};
	std::vector<Column> columns;
	QStringList headers;
	for (const auto &d : devices) {
		for (uint32_t c = 0; c < std::max<uint32_t>(1, d.channels); c += 2) {
			columns.push_back(Column{d.id, d.name, int(c)});
			headers << QString("%1\n%2").arg(QString::fromStdString(d.name), PairLabel(int(c), d.channels));
		}
	}
	auto *table = new QTableWidget(int(sources.size()), int(columns.size()), &dialog);
	DockStyle::NoFocusFrame(table);
	table->setHorizontalHeaderLabels(headers);
	QStringList rowNames;
	for (const OBSSource &s : sources)
		rowNames << QString::fromUtf8(obs_source_get_name(s));
	table->setVerticalHeaderLabels(rowNames);
	table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
	table->setSelectionMode(QAbstractItemView::NoSelection);
	for (int r = 0; r < int(sources.size()); r++) {
		const std::vector<Spec> current = ReadRoutes(sources[r]);
		for (int c = 0; c < int(columns.size()); c++) {
			auto *item = new QTableWidgetItem();
			item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
			Spec s;
			s.device = columns[c].device;
			s.channel = columns[c].channel;
			const bool on = std::find(current.begin(), current.end(), s) != current.end();
			item->setCheckState(on ? Qt::Checked : Qt::Unchecked);
			table->setItem(r, c, item);
		}
	}
	QObject::connect(table, &QTableWidget::itemChanged, &dialog, [&](QTableWidgetItem *item) {
		const int r = item->row(), c = item->column();
		if (r < 0 || r >= int(sources.size()) || c < 0 || c >= int(columns.size()))
			return;
		std::vector<Spec> list = ReadRoutes(sources[r]);
		Spec s;
		s.device = columns[c].device;
		s.deviceName = columns[c].name;
		s.channel = columns[c].channel;
		const bool had = std::find(list.begin(), list.end(), s) != list.end();
		if (item->checkState() == Qt::Checked && !had)
			list.push_back(s);
		else if (item->checkState() != Qt::Checked)
			list.erase(std::remove(list.begin(), list.end(), s), list.end());
		WriteRoutes(sources[r], list);
		Reconcile();
	});
	root->addWidget(table, 1);
	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	root->addWidget(buttons);
	dialog.resize(900, 520);
	dialog.exec();
}

} // namespace AudioRouting
