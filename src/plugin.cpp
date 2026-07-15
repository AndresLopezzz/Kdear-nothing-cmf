#include <QQmlExtensionPlugin>
#include <QQmlEngine>

#include "state.h"

// QML plugin for module `com.kdear`. Registers the singleton `KdearState`,
// which is the app-wide kdear::State object (battery/ANC/EQ/bass properties
// plus setANC/setEQ/setBass/scan/connect slots, all with NOTIFY signals).
// The Plasma widget does `import com.kdear 1.0` and reads/commands KdearState
// directly — the Bluetooth link runs in-process inside plasmashell.
class KdearPlugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QQmlExtensionInterface")

public:
    void registerTypes(const char* uri) override {
        // uri == "com.kdear"
        qmlRegisterSingletonInstance(uri, 1, 0, "KdearState", kdear::State::instance());
    }
};

#include "plugin.moc"
