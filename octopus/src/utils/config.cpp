#include "config.h"

#include <QFile>
#include <QIODeviceBase>
#include <QStandardPaths>
#include <QTextStream>

#define JSON_GET(V, J, KEY)                                                                                \
    if ((J).contains(KEY)) V = (J)[KEY].get<decltype(V)>()

namespace config
{
    void from_json(const json& j)
    {
        JSON_GET(language, j, "language");
        JSON_GET(theme, j, "theme");
    }

    json to_json()
    {
        json j;

        j["language"] = language;
        j["theme"]    = theme;

        return j;
    }
} // namespace config

namespace config
{
    void load()
    {
        configpath =
            QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/" + filename;
        // load configure file
        QString text;
        QFile   file(configpath);
        if (file.open(QIODevice::ReadWrite | QIODevice::Text)) {
            QTextStream in(&file);
            text = in.readAll();
        }

        // parse json string
        try {
            from_json(json::parse(text.toStdString()));
        }
        catch (json::parse_error&) {
        }
    }

    void save()
    {
        QFile file(configpath);

        if (!file.open(QIODevice::ReadWrite | QIODevice::Truncate | QIODevice::Text)) return;

        QTextStream out(&file);
        out << to_json().dump(4).c_str();

        file.close();
    }
} // namespace config
