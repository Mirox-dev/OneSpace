#pragma once

#include "models/AppData.h"

#include <QString>

// Загружает и атомарно сохраняет все данные приложения в одном JSON-файле.
class DataStorage
{
public:
    bool load(const QString &filePath, AppData &data, QString &errorText) const;
    bool save(const QString &filePath, const AppData &data, QString &errorText) const;
};
