#include "PythonBridge.h"
#include "../DataModels/EEGData.h"
#include <QDebug>
#include <QFile>
#include <stdexcept>

#ifndef SVL_PYTHON

bool PythonBridge::available() { return false; }

bool PythonBridge::loadFile(const QString &filePath, EEGData &) {
    qWarning() << "Built without Python, can't read" << filePath;
    return false;
}

PythonBridge::Result PythonBridge::run(const QString &, const EEGData &, const QVariantMap &, EEGData *) {
    throw std::runtime_error("This version of the app was built without Python, which this feature needs.");
}

#else

#pragma push_macro("slots")
#undef slots
#include <pybind11/embed.h>
#include <pybind11/numpy.h>
#pragma pop_macro("slots")

namespace py = pybind11;

bool PythonBridge::available() {
    if (Py_IsInitialized()) return true;
    try {
        py::initialize_interpreter();
        py::module_::import("sys").attr("path").attr("insert")(0, SVL_PY_SITE);
        PyEval_SaveThread();
        return true;
    } catch (const std::exception &e) {
        qWarning() << "Python failed to start:" << e.what();
        return false;
    }
}

static py::object toolModule(const QString &name) {
    py::dict modules = py::module_::import("sys").attr("modules");
    for (const char *file : {"svl_helpers", "svl_cleaning", "svl_analysis", "svl_files", "svl_script"}) {
        if (modules.contains(file)) continue;
        QFile source(QString(":/%1.py").arg(file));
        source.open(QIODevice::ReadOnly);
        py::object module = py::module_::import("types").attr("ModuleType")(file);
        modules[file] = module;
        py::exec(source.readAll().toStdString(), module.attr("__dict__"));
    }
    return modules[("svl_" + name).toUtf8().constData()];
}

static QString toQt(const py::handle &text) {
    return QString::fromStdString(text.cast<std::string>());
}

static double toMicrovolts(const EEGChannel &channel) {
    if (channel.unit == "mV") return 1e3;
    if (channel.unit == "V") return 1e6;
    return 1.0;
}

static py::array_t<double> toNumpy(const EEGData &data) {
    int count = data.channelCount();
    int length = count ? data.channel(0).sampleCount() : 0;
    for (const EEGChannel &ch : data.channels()) length = qMin(length, ch.sampleCount());

    py::array_t<double> array({count, length});
    auto samples = array.mutable_unchecked<2>();
    for (int c = 0; c < count; ++c) {
        double scale = toMicrovolts(data.channel(c));
        for (int i = 0; i < length; ++i) samples(c, i) = data.channel(c).data[i] * scale;
    }
    return array;
}

static void fromNumpy(const py::array_t<double> &array, EEGData &data) {
    auto samples = array.unchecked<2>();
    int count = qMin(int(samples.shape(0)), data.channelCount());
    for (int c = 0; c < count; ++c) {
        double scale = toMicrovolts(data.channel(c));
        QVector<double> &channel = data.channel(c).data;
        channel.resize(samples.shape(1));
        for (int i = 0; i < channel.size(); ++i) channel[i] = samples(c, i) / scale;
    }
}

static py::object toRaw(const EEGData &data) {
    py::module_ mne = py::module_::import("mne");
    py::list names, onsets, durations, labels;
    for (const EEGChannel &ch : data.channels()) names.append(ch.label.toStdString());
    for (const EEGEvent &ev : data.events()) {
        onsets.append(ev.onset);
        durations.append(ev.duration);
        labels.append(ev.label.toStdString());
    }
    double rate = data.channelCount() ? data.channel(0).samplingRate : 1.0;
    py::object info = mne.attr("create_info")(names, rate, "eeg");
    py::object volts = toNumpy(data).attr("__mul__")(1e-6);
    py::object raw = mne.attr("io").attr("RawArray")(volts, info, py::arg("verbose") = "error");
    raw.attr("set_annotations")(mne.attr("Annotations")(onsets, durations, labels));
    return raw;
}

static void addChannels(const py::object &raw, EEGData &data) {
    const QStringList voltTypes = {"eeg", "eog", "ecg", "emg", "seeg"};
    double rate = raw.attr("info")["sfreq"].cast<double>();
    py::list names = raw.attr("ch_names");
    py::list types = raw.attr("get_channel_types")();
    py::array_t<double> array = raw.attr("get_data")();
    auto samples = array.unchecked<2>();
    for (int c = 0; c < samples.shape(0); ++c) {
        bool volts = voltTypes.contains(toQt(types[c]));
        double scale = volts ? 1e6 : 1.0;
        EEGChannel channel;
        channel.label = toQt(names[c]);
        channel.unit = volts ? "uV" : "";
        channel.samplingRate = rate;
        channel.data.resize(samples.shape(1));
        for (int i = 0; i < channel.data.size(); ++i) channel.data[i] = samples(c, i) * scale;
        data.addChannel(channel);
    }
}

static void addEvents(const py::object &raw, EEGData &data) {
    py::object notes = raw.attr("annotations");
    py::list onsets = notes.attr("onset").attr("tolist")();
    py::list durations = notes.attr("duration").attr("tolist")();
    py::list labels = notes.attr("description").attr("tolist")();
    double start = 0.0;
    if (!notes.attr("orig_time").is_none()) start = raw.attr("first_time").cast<double>();
    for (size_t i = 0; i < py::len(onsets); ++i)
        data.addEvent({onsets[i].cast<double>() - start, durations[i].cast<double>(), toQt(labels[i])});
}

static void fromRaw(const py::object &raw, EEGData &data) {
    data.clear();
    addChannels(raw, data);
    addEvents(raw, data);
}

bool PythonBridge::loadFile(const QString &filePath, EEGData &data) {
    if (!available()) return false;
    py::gil_scoped_acquire gil;
    try {
        fromRaw(toolModule("files").attr("read")(filePath.toStdString()), data);
        return data.channelCount() > 0;
    } catch (const std::exception &e) {
        qWarning() << "Could not read" << filePath << ":" << e.what();
        return false;
    }
}

static py::dict toPython(const QVariantMap &args) {
    py::dict result;
    for (auto it = args.begin(); it != args.end(); ++it) {
        py::str key(it.key().toStdString());
        if (it->type() == QVariant::Int) result[key] = it->toInt();
        else if (it->type() == QVariant::Double) result[key] = it->toDouble();
        else result[key] = it->toString().toStdString();
    }
    return result;
}

static PythonBridge::Result toResult(const py::dict &answer) {
    PythonBridge::Result result;
    result.text = toQt(answer["text"]);
    result.changed = answer.contains("raw") || answer.contains("data") || answer.contains("events");
    if (!answer.contains("png")) return result;
    result.png = QByteArray::fromStdString(answer["png"].cast<std::string>());
    for (py::handle title : answer["header"]) result.header << toQt(title);
    for (py::handle row : answer["rows"]) {
        QStringList cells;
        for (py::handle cell : row) cells << toQt(cell);
        result.rows << cells;
    }
    return result;
}

static void replaceRecording(const py::object &raw, EEGData &data) {
    EEGData changed;
    fromRaw(raw, changed);
    for (int c = 0; c < changed.channelCount(); ++c) {
        EEGChannel &channel = changed.channel(c);
        for (const EEGChannel &old : data.channels()) {
            if (old.label != channel.label) continue;
            channel.group = old.group;
            channel.color = old.color;
            channel.note = old.note;
        }
    }
    data.setChannels(changed.channels());
    data.setEvents(changed.events());
}

static void applyChanges(const py::dict &answer, EEGData &data) {
    if (answer.contains("raw")) replaceRecording(answer["raw"], data);
    if (answer.contains("data")) fromNumpy(answer["data"].cast<py::array_t<double>>(), data);
    if (answer.contains("rate")) {
        double rate = answer["rate"].cast<double>();
        for (int c = 0; c < data.channelCount(); ++c) data.channel(c).samplingRate = rate;
    }
    if (answer.contains("events")) {
        QVector<EEGEvent> events;
        for (py::handle ev : answer["events"]) {
            py::tuple parts = ev.cast<py::tuple>();
            events.append({parts[0].cast<double>(), parts[1].cast<double>(), toQt(parts[2])});
        }
        data.setEvents(events);
    }
    emit data.dataChanged();
}

PythonBridge::Result PythonBridge::run(const QString &function, const EEGData &data, const QVariantMap &args,
                                       EEGData *out) {
    if (data.isEmpty()) throw std::runtime_error("No data loaded.");
    for (const EEGChannel &ch : data.channels()) {
        if (ch.samplingRate != data.channel(0).samplingRate)
            throw std::runtime_error("The channels have different sampling rates, which this feature can't handle yet.");
    }
    if (!available()) throw std::runtime_error("Python could not start.");

    py::gil_scoped_acquire gil;
    try {
        py::object module = toolModule(function.section('.', 0, 0));
        py::object method = module.attr(function.section('.', 1).toUtf8().constData());
        py::dict answer = method(toRaw(data), **toPython(args));
        if (out) applyChanges(answer, *out);
        return toResult(answer);
    } catch (py::error_already_set &e) {
        qWarning() << e.what();
        throw std::runtime_error(py::str(e.value()).cast<std::string>());
    }
}

#endif
