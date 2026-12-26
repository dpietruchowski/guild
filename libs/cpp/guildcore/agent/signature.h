#pragma once
#include <QString>

QString signMessage(const QString& sender, const QString& text);
QString messageSender(const QString& text);
QString messageBody(const QString& text);
bool isUser(const QString& sender);
