#pragma once
#include <QGuiApplication>
#include <QObject>
#include <QStyleHints>
#include <QJniObject>

namespace hop {
// Системная цветовая схема Android передаётся общим QML-компонентам.
class AndroidAppearance final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    Q_PROPERTY(bool motionEnabled READ motionEnabled NOTIFY changed)
public:
    explicit AndroidAppearance(QObject *parent = nullptr) : QObject(parent) {
        connect(qGuiApp->styleHints(), &QStyleHints::colorSchemeChanged, this, &AndroidAppearance::changed);
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, &AndroidAppearance::changed);
    }
    bool dark() const { return qGuiApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark; }
    bool motionEnabled() const {
        return QJniObject::callStaticMethod<jboolean>("android/animation/ValueAnimator", "areAnimatorsEnabled", "()Z");
    }
signals:
    void changed();
};
}
