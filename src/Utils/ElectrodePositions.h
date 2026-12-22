#pragma once
#include <QString>

struct ElectrodePos {
    const char *name;
    double x, y, z;
};

inline bool sameElectrode(const QString &label, const QString &name) {
    return label.trimmed().remove('.').compare(name, Qt::CaseInsensitive) == 0;
}

inline const ElectrodePos *electrodePosition(const QString &label) {
    static const ElectrodePos table[] = {
        {"FP1", -2.9, 8.4, -0.7},
        {"FPZ", 0.0, 8.8, -0.2},
        {"FP2", 3.0, 8.5, -0.7},
        {"AF9", -4.9, 6.4, -4.8},
        {"AF7", -5.5, 6.9, -1.1},
        {"AF5", -4.5, 7.3, 0.6},
        {"AF3", -3.4, 7.7, 2.1},
        {"AF1", -1.8, 8.0, 3.3},
        {"AFZ", 0.0, 8.1, 3.5},
        {"AF2", 2.0, 8.0, 3.3},
        {"AF4", 3.6, 7.8, 2.2},
        {"AF6", 4.7, 7.4, 0.6},
        {"AF8", 5.6, 7.0, -1.1},
        {"AF10", 5.0, 6.4, -4.8},
        {"F9", -7.0, 4.2, -5.0},
        {"F7", -7.0, 4.2, -1.1},
        {"F5", -6.4, 4.8, 1.7},
        {"F3", -5.0, 5.3, 4.2},
        {"F1", -2.7, 5.7, 6.0},
        {"FZ", 0.0, 5.9, 6.6},
        {"F2", 3.0, 5.8, 6.0},
        {"F4", 5.2, 5.4, 4.1},
        {"F6", 6.8, 5.0, 1.6},
        {"F8", 7.3, 4.4, -1.2},
        {"F10", 7.2, 4.2, -5.0},
        {"FT9", -8.4, 1.5, -5.0},
        {"FT7", -8.1, 1.4, -1.1},
        {"FC5", -7.7, 1.9, 2.4},
        {"FC3", -6.0, 2.3, 5.6},
        {"FC1", -3.4, 2.6, 8.0},
        {"FCZ", 0.0, 2.7, 8.9},
        {"FC2", 3.5, 2.6, 7.9},
        {"FC4", 6.2, 2.4, 5.6},
        {"FC6", 8.0, 2.0, 2.4},
        {"FT8", 8.2, 1.5, -1.1},
        {"FT10", 8.4, 1.4, -5.1},
        {"T9", -8.6, -1.6, -4.8},
        {"T7", -8.4, -1.6, -0.9},
        {"C5", -8.0, -1.4, 2.9},
        {"C3", -6.5, -1.2, 6.4},
        {"C1", -3.6, -1.0, 9.0},
        {"CZ", 0.0, -0.9, 10.0},
        {"C2", 3.8, -1.0, 8.8},
        {"C4", 6.7, -1.1, 6.4},
        {"C6", 8.3, -1.3, 2.9},
        {"T8", 8.5, -1.5, -0.9},
        {"T10", 8.6, -1.6, -4.8},
        {"TP9", -8.6, -4.7, -4.6},
        {"TP7", -8.5, -4.6, -0.7},
        {"CP5", -8.0, -4.7, 3.1},
        {"CP3", -6.4, -4.7, 6.6},
        {"CP1", -3.6, -4.7, 9.1},
        {"CPZ", 0.0, -4.7, 9.9},
        {"CP2", 3.8, -4.7, 9.1},
        {"CP4", 6.7, -4.7, 6.6},
        {"CP6", 8.3, -4.6, 3.1},
        {"TP8", 8.6, -4.6, -0.7},
        {"TP10", 8.6, -4.7, -4.6},
        {"P9", -7.3, -7.4, -4.1},
        {"P7", -7.2, -7.3, -0.2},
        {"P5", -6.7, -7.6, 2.8},
        {"P3", -5.3, -7.9, 5.6},
        {"P1", -2.9, -8.1, 7.5},
        {"PZ", 0.0, -8.1, 8.3},
        {"P2", 3.2, -8.0, 7.7},
        {"P4", 5.6, -7.9, 5.7},
        {"P6", 6.8, -7.6, 2.8},
        {"P8", 7.3, -7.3, -0.3},
        {"P10", 7.4, -7.4, -4.1},
        {"PO9", -5.5, -9.8, -3.5},
        {"PO7", -5.5, -9.8, 0.3},
        {"PO5", -4.8, -9.9, 2.2},
        {"PO3", -3.7, -10.1, 3.7},
        {"PO1", -1.9, -10.2, 4.7},
        {"POZ", 0.0, -10.2, 5.1},
        {"PO2", 2.0, -10.2, 4.6},
        {"PO4", 3.7, -10.1, 3.6},
        {"PO6", 5.0, -9.9, 2.2},
        {"PO8", 5.6, -9.8, 0.3},
        {"PO10", 5.5, -9.8, -3.6},
        {"O1", -2.9, -11.2, 0.9},
        {"OZ", 0.0, -11.5, 1.5},
        {"O2", 3.0, -11.2, 0.9},
        {"O9", -3.0, -11.5, -2.9},
        {"IZ", 0.0, -11.9, -2.3},
        {"O10", 3.0, -11.4, -2.9},
        {"T3", -8.4, -1.6, -0.9},
        {"T5", -7.2, -7.3, -0.2},
        {"T4", 8.5, -1.5, -0.9},
        {"T6", 7.3, -7.3, -0.3},
    };
    for (const ElectrodePos &electrode : table) {
        if (sameElectrode(label, electrode.name)) return &electrode;
    }
    return nullptr;
}

inline QString headRegion(const QString &label) {
    QString name = label.trimmed().toUpper();
    if (name.startsWith("EEG ")) name = name.mid(4);
    if (name.startsWith("FT") || name.startsWith("T")) return "Temporal";
    if (name.startsWith("FC") || name.startsWith("C")) return "Central";
    if (name.startsWith("F") || name.startsWith("AF")) return "Frontal";
    if (name.startsWith("PO") || name.startsWith("O") || name.startsWith("I")) return "Occipital";
    if (name.startsWith("P")) return "Parietal";
    return "Other";
}
