#include <QQmlExtensionPlugin>
#include <QQmlEngine>
#include <QJSEngine>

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
        // uri == "com.kdear". Use the callback form (not registerSingletonInstance):
        // the engine invokes it on its OWN thread the first time KdearState is
        // used, so the State QObject gets the correct thread affinity. Creating
        // the singleton at registerTypes() time can land it on the plugin
        // loader thread, which QML rejects ("must live in the same thread as
        // the engine") — leaving KdearState null with no methods/properties.
        qmlRegisterSingletonType<kdear::State>(uri, 1, 0, "KdearState",
            [](QQmlEngine* engine, QJSEngine*) -> QObject* {
                kdear::State* s = kdear::State::instance();
                engine->setObjectOwnership(s, QQmlEngine::CppOwnership);
                return s;
            });
    }
};

#include "plugin.moc"
