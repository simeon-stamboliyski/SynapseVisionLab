#pragma once
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "../DataModels/EEGData.h"

inline QString channelInfoPath(const QString &filePath) {
    return filePath + ".channels.json";
}

inline void loadChannelInfo(const QString &filePath, EEGData &data) {
    QFile file(channelInfoPath(filePath));
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonArray list = QJsonDocument::fromJson(file.readAll()).array();
    for (int i = 0; i < qMin(list.size(), data.channelCount()); ++i) {
        const QJsonObject info = list[i].toObject();
        data.channel(i).group = info["group"].toString();
        data.channel(i).color = info["color"].toString();
        data.channel(i).note = info["note"].toString();
    }
}

inline void saveChannelInfo(const QString &filePath, const EEGData &data) {
    QJsonArray list;
    bool any = false;
    for (const EEGChannel &ch : data.channels()) {
        list.append(QJsonObject{{"label", ch.label}, {"group", ch.group}, {"color", ch.color}, {"note", ch.note}});
        if (!ch.group.isEmpty() || !ch.color.isEmpty() || !ch.note.isEmpty()) any = true;
    }
    QFile file(channelInfoPath(filePath));
    if (!any) file.remove();
    else if (file.open(QIODevice::WriteOnly)) file.write(QJsonDocument(list).toJson());
}
