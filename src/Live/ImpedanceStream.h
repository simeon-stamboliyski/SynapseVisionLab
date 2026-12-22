#pragma once
#include <QString>
#include <lsl_cpp.h>

inline bool isImpedance(const lsl::stream_info &stream) {
    QString text = QString::fromStdString(stream.type() + " " + stream.name());
    return text.contains("imped", Qt::CaseInsensitive) && stream.channel_format() != lsl::cf_string;
}
