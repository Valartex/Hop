#include <QDir>
#include <QGuiApplication>
#include <QFontDatabase>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlFileSelector>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QJSValue>
#include <QTest>
#include <cmath>

namespace {
QQuickItem *findItem(QQuickItem *item, const QString &name) {
    if (item->objectName() == name) { return item; }
    for (auto *child : item->childItems()) {
        if (auto *found = findItem(child, name)) { return found; }
    }
    return nullptr;
}
void pointerGesture(QQuickWindow *window, QPoint from, QPoint to) {
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, from);
    for (int step = 1; step <= 12; ++step) QTest::mouseMove(window, from + (to - from) * step / 12, 20);
    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, to);
    QTest::qWait(200);
}
}

class AndroidMaterialTest : public QObject {
    Q_OBJECT
private slots:
    void subscriptionWidthSurvivesScrollbarChanges() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", true}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible:true; width:390; height:700
    ListModel {
        id:sample
        Component.onCompleted: { for(let n=0;n<40;++n) append({serverId:"a"+n,name:"Location "+n,serviceId:"svc",serviceName:"Demo VPN",serverDescription:"VLESS",isServerFromGatewayApi:false,isSubscriptionExpired:false,isSubscriptionExpiringSoon:false}); }
    }
    HopDashboard { anchors.fill:parent; selectedServerId:"a0"; selectedServerName:"Location 0"; serverModel:sample; locationsAvailable:true; subscriptionCount:1; serviceNames:({svc:"Demo VPN"}); expandedServices:({svc:false}) }
})", QUrl("qrc:/subscription-width-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        QTest::qWait(150);
        auto *view = findItem(window->contentItem(), "hopServersList"); QVERIFY(view);
        const auto headerWidth = [&]() { return findItem(window->contentItem(), "hopServiceHeader_svc")->width(); };
        const auto toggle = [&]() {
            auto *title = findItem(window->contentItem(), "hopServiceTitle_svc"); QVERIFY(title);
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, title->mapToScene(title->boundingRect().center()).toPoint());
        };
        QVERIFY(view->property("contentHeight").toReal() < view->height());
        const auto collapsedWidth = headerWidth();
        toggle();
        QTRY_VERIFY(view->property("contentHeight").toReal() > view->height());
        QTest::qWait(100);
        QCOMPARE(headerWidth(), collapsedWidth);
        toggle();
        QTRY_VERIFY(view->property("contentHeight").toReal() < view->height());
        QCOMPARE(headerWidth(), collapsedWidth);
        QCOMPARE(warnings.count(), 0);
    }
    void dialogDismissesWithoutCancelButton() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", true}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible:true; width:390; height:844
    HopDialog {
        objectName:"dismissDialog"; title:"Добавление подключения"; width:parent.width-32
        modal:true; standardButtons:Dialog.Ok | Dialog.Cancel
        Label { text:"Проверка закрытия формы" }
    }
})", QUrl("qrc:/dialog-dismiss-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        auto *dialog = window->findChild<QObject *>("dismissDialog"); QVERIFY(dialog);
        QSignalSpy rejected(dialog, SIGNAL(rejected())); QSignalSpy accepted(dialog, SIGNAL(accepted()));
        QVERIFY(QMetaObject::invokeMethod(dialog, "open")); QTest::qWait(150);
        QQmlExpression cancelButton(qmlContext(dialog), dialog, "footer.standardButton(Dialog.Cancel) !== null");
        const auto hasCancel = cancelButton.evaluate(); QVERIFY(!cancelButton.hasError()); QVERIFY(!hasCancel.toBool());
        auto *dismiss = findItem(window->contentItem(), "hopDialogDismiss"); QVERIFY(dismiss && dismiss->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, dismiss->mapToScene(dismiss->boundingRect().center()).toPoint());
        QTRY_COMPARE(rejected.count(), 1); QCOMPARE(accepted.count(), 0);
        QVERIFY(QMetaObject::invokeMethod(dialog, "open")); QTest::qWait(100);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_COMPARE(rejected.count(), 2); QCOMPARE(accepted.count(), 0);
        QCOMPARE(warnings.count(), 0);
    }
    void compactLocationMetadata_data() {
        QTest::addColumn<int>("width"); QTest::addColumn<bool>("dark");
        QTest::newRow("360-light") << 360 << false;
        QTest::newRow("390-light") << 390 << false;
        QTest::newRow("360-dark") << 360 << true;
        QTest::newRow("390-dark") << 390 << true;
    }
    void compactLocationMetadata() {
        QFETCH(int, width); QFETCH(bool, dark);
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", dark}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible:true; width:390; height:1000
    ListModel {
        id: sample
        ListElement { serverId:"a"; name:"Амстердам"; serviceId:"svc"; serviceName:"BlancVPN"; serverDescription:"VLESS / Reality"; isServerFromGatewayApi:false; isSubscriptionExpired:false; isSubscriptionExpiringSoon:false }
        ListElement { serverId:"b"; name:"Нидерланды, Extra"; serviceId:"svc"; serviceName:"BlancVPN"; serverDescription:"VLESS / Reality"; isServerFromGatewayApi:false; isSubscriptionExpired:false; isSubscriptionExpiringSoon:false }
        ListElement { serverId:"c"; name:"Локация с достаточно длинным названием для проверки переноса"; serviceId:"long"; serviceName:"Amnezia Premium с длинным названием"; serverDescription:"AmneziaWG 2.0"; isServerFromGatewayApi:false; isSubscriptionExpired:false; isSubscriptionExpiringSoon:false }
    }
    HopDashboard {
        anchors.fill:parent; selectedServerId:"a"; selectedServerName:"Амстердам"; connected:true
        subscriptionCount:2; locationsAvailable:true; healthAvailable:true; serverModel:sample
        expandedServices: ({svc:true,long:true})
        serviceNames: ({svc:"BlancVPN",long:"Amnezia Premium с длинным названием"})
        serviceStatuses: ({svc:{message:"Обновлено 17.12 21:32"},long:{message:"Обновлено 17.12 21:32"}})
        locationMarks: ({a:{serviceName:"BlancVPN",available:true}, b:{serviceName:"BlancVPN",available:true,automaticMember:true,priority:2,restrictedNetwork:true}, c:{serviceName:"Amnezia Premium",available:true,automaticMember:true,allLocations:true,restrictedNetwork:true}})
        healthStatuses: ({a:{state:"reachable",latencyMs:225},b:{state:"reachable",latencyMs:225}})
    }
})", QUrl("qrc:/compact-metadata-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        window->setWidth(width); QTest::qWait(200);
        const auto visual = [&](const QString &name) { return findItem(window->contentItem(), name); };
        auto *plain = visual("hopLocationRow_0"); auto *marked = visual("hopLocationRow_1");
        QVERIFY(plain && marked); QVERIFY(std::abs(plain->height() - marked->height()) <= 1);
        auto *title = visual("hopLocationTitle_b"); auto *metadata = visual("hopLocationMetadata_b");
        auto *pool = visual("hopPoolBadge_b"); auto *bypass = visual("hopRestrictedBadge_b");
        QVERIFY(title && metadata && pool && bypass);
        QVERIFY(pool->isVisible() && bypass->isVisible());
        const auto bounds = [](QQuickItem *item) { return item->mapRectToScene(item->boundingRect()); };
        QVERIFY(pool->height() <= 22 && bypass->height() <= 22);
        QVERIFY(pool->width() + bypass->width() <= 100);
        QVERIFY(std::abs(bounds(metadata).center().y() - bounds(pool).center().y()) <= 1);
        QVERIFY(bounds(metadata).right() <= bounds(pool).left());
        QVERIFY(bounds(pool).right() <= bounds(bypass).left());
        QVERIFY(bounds(bypass).bottom() <= bounds(marked).bottom() - 4);
        auto *serviceTitle = visual("hopServiceTitle_svc"); QVERIFY(serviceTitle);
        auto *chevron = visual("hopServiceLeadingChevron_svc"); QVERIFY(chevron);
        QVERIFY(bounds(chevron).right() <= bounds(serviceTitle).left());
        auto *header = visual("hopServiceHeader_svc"); auto *textBlock = visual("hopServiceTextBlock_svc");
        auto *handle = visual("hopServiceDrag_svc"); QVERIFY(header && textBlock && handle);
        for (auto *item : {chevron, textBlock, handle})
            QVERIFY(std::abs(bounds(item).center().y() - bounds(header).center().y()) <= 1);
        QCOMPARE(pool->property("text").toString(), QStringLiteral("АП: 2"));
        auto *serviceAction = visual("hopServiceActions_svc"); auto *locationAction = visual("hopDetailsButton_1");
        QVERIFY(serviceAction && locationAction);
        QVERIFY(std::abs(bounds(serviceAction).right() - bounds(locationAction).right()) <= 1);
        QVERIFY(std::abs(bounds(serviceAction).center().y() - bounds(header).center().y()) <= 1);
        auto *latency = visual("hopCurrentLatency"); auto *rates = visual("hopTrafficRates");
        auto *routing = visual("hopRoutingMode"); auto *status = visual("hopConnectionStatus");
        QVERIFY(latency && rates && routing && status && latency->isVisible());
        QCOMPARE(latency->property("text").toString(), QStringLiteral("Время ответа: 225 мс"));
        QVERIFY(!status->property("text").toString().contains(QStringLiteral("Время ответа")));
        QCOMPARE(latency->property("font").value<QFont>().pixelSize(), routing->property("font").value<QFont>().pixelSize());
        QVERIFY(bounds(latency).bottom() < bounds(rates).top());
        auto *longTitle = visual("hopLocationTitle_c"); auto *longService = visual("hopServiceTitle_long");
        QVERIFY(longTitle && longService);
        QVERIFY(!longTitle->property("truncated").toBool() && !longService->property("truncated").toBool());
        QVERIFY(longTitle->property("contentHeight").toReal() <= longTitle->height() + 1);
        QVERIFY(longService->property("contentHeight").toReal() <= longService->height() + 1);
        const auto capture = qEnvironmentVariable("HOP_TEST_CAPTURE_DIR");
        if (!capture.isEmpty()) window->grabWindow().save(QDir(capture).filePath(QString("compact-%1-%2.png").arg(width).arg(dark ? "dark" : "light")));
        const auto radius = header->property("cornerRadius").toReal();
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, serviceTitle->mapToScene(serviceTitle->boundingRect().center()).toPoint());
        QTest::qWait(100);
        QCOMPARE(header->property("cornerRadius").toReal(), radius);
        QCOMPARE(warnings.count(), 0);
    }
    void reducedMotionAppliesPressedShapeImmediately() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", false}, {"motionEnabled", false}});
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible:true; width:360; height:640
    HopButton { objectName:"motionButton"; anchors.centerIn:parent; text:"Подключить"; emphasized:true }
})", QUrl("qrc:/reduced-motion-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        QTest::qWait(100);
        auto *button = findItem(window->contentItem(), "motionButton"); QVERIFY(button);
        auto *background = button->property("background").value<QQuickItem *>(); QVERIFY(background);
        const auto center = button->mapToScene(button->boundingRect().center()).toPoint();
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, center);
        QCOMPARE(background->property("radius").toReal(), 12.0);
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, center);
        QCOMPARE(background->property("radius").toReal(), background->height() / 2);
    }
    void connectedPoolCanRemoveLocation() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", true}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 390; height: 900
    QtObject {
        id: pool; objectName: "connectedPool"
        property int mode: 2; property bool switchOnNetworkChange: true; property int restrictedMode: 0
        property var countries: []
        property var priorities: [{kind:"location",key:"active",locationName:"Текущая локация",serviceName:"VPN",restrictedNetwork:true},
            {kind:"location",key:"standby",locationName:"Запасная локация",serviceName:"VPN",restrictedNetwork:false}]
        function removePriority(row) { priorities = priorities.filter((entry, index) => index !== row); return true; }
    }
    HopLocationPolicy { width: parent.width; catalog: pool; selectionLocked: true }
})", QUrl("qrc:/connected-pool-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        QTest::qWait(200);
        auto *badge = findItem(window->contentItem(), "hopPriorityListRestricted_0"); QVERIFY(badge && badge->isVisible());
        auto *row = findItem(window->contentItem(), "hopPriorityListSwipe_0"); QVERIFY(row);
        QVERIFY(row->height() <= 56);
        QCOMPARE(row->property("actionForeground").value<QColor>(), QColor("#ffdad6"));
        const auto from = row->mapToScene(QPointF(row->width() * 0.7, row->height() / 2)).toPoint();
        pointerGesture(window, from, from - QPoint(150, 0));
        auto *pool = window->findChild<QObject *>("connectedPool"); QVERIFY(pool);
        const auto poolSize = [pool]() {
            auto value = pool->property("priorities");
            if (value.metaType() == QMetaType::fromType<QJSValue>()) value = value.value<QJSValue>().toVariant();
            return value.toList().size();
        };
        QCOMPARE(poolSize(), 2);
        auto *remove = findItem(window->contentItem(), "hopPriorityListDelete_0"); QVERIFY(remove);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, remove->mapToScene(remove->boundingRect().center()).toPoint());
        QTRY_COMPARE(poolSize(), 1);
        QCOMPARE(warnings.count(), 0);
    }
    void subscriptionGesturesAndBlockedDeletion() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", false}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 390; height: 844
    ListModel {
        id: sample
        ListElement { serverId:"a1"; name:"Amsterdam"; serviceId:"a"; serviceName:"First VPN"; serverDescription:"VLESS"; isServerFromGatewayApi:false; isSubscriptionExpired:false; isSubscriptionExpiringSoon:false }
        ListElement { serverId:"b1"; name:"Berlin"; serviceId:"b"; serviceName:"Second VPN"; serverDescription:"VLESS"; isServerFromGatewayApi:false; isSubscriptionExpired:false; isSubscriptionExpiringSoon:false }
    }
    HopDashboard {
        anchors.fill: parent; selectedServerId:"a1"; selectedServerName:"Amsterdam"; connected:true
        subscriptionCount:2; locationsAvailable:true; serverModel:sample
        serviceNames: ({a:"First VPN",b:"Second VPN"})
        locationMarks: ({a1:{serviceName:"First VPN",available:true,restrictedNetwork:true},b1:{serviceName:"Second VPN",available:true}})
        serviceActions: ({a:{canRemove:false,removeReason:"Отключите VPN"},b:{canRemove:false,removeReason:"Отключите VPN"}})
    }
})", QUrl("qrc:/subscription-gestures-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        QTest::qWait(200);
        auto *dashboard = findItem(window->contentItem(), "hopDashboard"); QVERIFY(dashboard);
        QSignalSpy moves(dashboard, SIGNAL(serviceMoveRequested(QString,int)));
        QSignalSpy removals(dashboard, SIGNAL(serviceRemoveRequested(QString)));
        auto *first = findItem(window->contentItem(), "hopServiceDrag_a"); QVERIFY(first);
        auto *second = findItem(window->contentItem(), "hopServiceDrag_b"); QVERIFY(second);
        pointerGesture(window, second->mapToScene(second->boundingRect().center()).toPoint(),
            first->mapToScene(first->boundingRect().center()).toPoint() - QPoint(0, 10));
        QTRY_COMPARE(moves.count(), 1); QCOMPARE(moves.first()[0].toString(), QStringLiteral("b")); QCOMPARE(moves.first()[1].toInt(), 0);
        auto *card = findItem(window->contentItem(), "hopServiceHeader_a"); QVERIFY(card);
        const auto from = card->mapToScene(QPointF(card->width() * 0.6, card->height() / 2)).toPoint();
        pointerGesture(window, from, from - QPoint(140, 0));
        const auto capture = qEnvironmentVariable("HOP_TEST_CAPTURE_DIR");
        if (!capture.isEmpty()) window->grabWindow().save(QDir(capture).filePath("subscription-gesture.png"));
        auto *remove = findItem(window->contentItem(), "hopServiceDelete_a"); QVERIFY(remove);
        QSignalSpy blocked(card, SIGNAL(blockedRequested(QString)));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, remove->mapToScene(remove->boundingRect().center()).toPoint());
        QTRY_COMPARE(blocked.count(), 1); QCOMPARE(removals.count(), 0);
        dashboard->setProperty("connected", false);
        dashboard->setProperty("serviceActions", QVariantMap{{"a", QVariantMap{{"canRemove", true}}}, {"b", QVariantMap{{"canRemove", true}}}});
        QTRY_VERIFY(card->property("deleteEnabled").toBool());
        QCOMPARE(card->property("actionForeground").value<QColor>(), QColor("#410002"));
        QTest::qWait(100);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, remove->mapToScene(remove->boundingRect().center()).toPoint());
        QTRY_COMPARE(removals.count(), 1); QCOMPARE(removals.first()[0].toString(), QStringLiteral("a"));
        QCOMPARE(warnings.count(), 0);
    }
    void mobileRouteForm_data() {
        QTest::addColumn<int>("width");
        QTest::newRow("portrait") << 360;
        QTest::newRow("landscape") << 840;
    }
    void mobileRouteForm() {
        QFETCH(int, width);
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", false}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 360; height: 700
    HopRoutesEditor { anchors.fill: parent; policy: null }
})", QUrl("qrc:/mobile-route-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        window->setWidth(width); window->setHeight(width > 700 ? 360 : 700);
        auto *dialog = window->findChild<QObject *>("hopRouteEditorDialog"); QVERIFY(dialog);
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTest::qWait(200);
        auto *kind = findItem(window->contentItem(), "hopRoutesKind"); QVERIFY(kind);
        auto *value = findItem(window->contentItem(), "hopRoutesValue"); QVERIFY(value);
        auto *target = findItem(window->contentItem(), "hopRoutesTarget"); QVERIFY(target);
        QVERIFY(value->width() >= 240);
        QVERIFY(std::abs(value->width() - kind->width()) < 2);
        QVERIFY(target->mapToScene(QPointF()).y() > value->mapToScene(QPointF()).y());
        QVERIFY(dialog->property("y").toReal() + dialog->property("height").toReal() <= window->height());
        auto *scroll = findItem(window->contentItem(), "hopRouteFormScroll"); QVERIFY(scroll);
        auto *footer = qobject_cast<QQuickItem *>(dialog->property("footer").value<QObject *>()); QVERIFY(footer);
        QVERIFY(scroll->mapRectToScene(scroll->boundingRect()).bottom() <= footer->mapToScene(QPointF()).y() + 1);
        QCOMPARE(warnings.count(), 0);
    }
    void mobileStatistics_data() {
        QTest::addColumn<bool>("filled");
        QTest::newRow("empty") << false;
        QTest::newRow("filled") << true;
    }
    void mobileStatistics() {
        QFETCH(bool, filled);
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", false}});
        engine.rootContext()->setContextProperty("Filled", filled);
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 360; height: 700
    QtObject {
        id: history
        signal historyChanged()
        function history(id, period) {
            const now = Date.now()
            return {samples: Filled ? [{at:now-20000,latencyMs:90,ok:true},{at:now-10000,latencyMs:150,ok:true}] : [],
                count:Filled ? 2 : 0, failures:0, minimum:90,average:120,maximum:150,
                windowStart:now-60000,windowEnd:now}
        }
    }
    HopLocationStatsDialog {
        objectName:"auditStats"; controller:history; locationId:"example"
        info: ({name:"Подписка с длинным названием и полным названием локации", protocol:"VLESS / Reality"})
    }
})", QUrl("qrc:/mobile-statistics-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        auto *statistics = window->findChild<QObject *>("auditStats"); QVERIFY(statistics);
        QVERIFY(QMetaObject::invokeMethod(statistics, "open"));
        QTest::qWait(200);
        auto *popup = statistics->findChild<QObject *>("hopLocationStatsPopup"); QVERIFY(popup);
        QVERIFY(popup->property("width").toReal() > 200);
        QVERIFY(popup->property("x").toReal() + popup->property("width").toReal() <= window->width());
        QVERIFY(popup->property("y").toReal() + popup->property("height").toReal() <= window->height());
        auto *close = findItem(window->contentItem(), "hopDialogCloseButton"); QVERIFY(close);
        const auto bounds = close->mapRectToScene(close->boundingRect());
        QVERIFY(bounds.bottom() <= window->height() && bounds.right() <= window->width());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, bounds.center().toPoint());
        QTRY_VERIFY(!statistics->property("visible").toBool());
        QCOMPARE(warnings.count(), 0);
    }
    void phonePolicyFieldsFit() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", false}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 360; height: 640
    HopLocationPolicy { anchors.fill: parent; catalog: null }
})", QUrl("qrc:/mobile-policy-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        QTest::qWait(150);
        auto *threshold = findItem(window->contentItem(), "hopLatencyThreshold"); QVERIFY(threshold);
        auto *duration = findItem(window->contentItem(), "hopLatencyDuration"); QVERIFY(duration);
        QVERIFY(std::abs(threshold->width() - duration->width()) < 2);
        QVERIFY(std::abs(threshold->mapToScene(QPointF()).y() - duration->mapToScene(QPointF()).y()) < 2);
        QVERIFY(duration->mapRectToScene(duration->boundingRect()).right() <= window->width());
        QCOMPARE(warnings.count(), 0);
    }
    void mobileOrderList_data() {
        QTest::addColumn<int>("width"); QTest::addColumn<bool>("dark");
        QTest::newRow("360-light") << 360 << false;
        QTest::newRow("390-dark") << 390 << true;
    }
    void mobileOrderList() {
        QFETCH(int, width); QFETCH(bool, dark);
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", dark}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 360; height: 640
    ColumnLayout {
    anchors.fill: parent
    HopOrderTable {
        objectName: "auditList"; Layout.fillWidth: true
        minimumColumnsWidth: 720
        mobileTitleRole: "value"; mobileSubtitleRoles: ["kind", "target"]
        mobileDetailRole:"updated"; hasRefreshAction:true
        columns: [{title:"Приоритет",role:"row",width:100}, {title:"Правило",role:"value",stretch:1}, {title:"Автообновление",role:"autoUpdate",checkbox:true}]
        rows: [{value:"PRIVATE",kind:"GeoIP",target:"Напрямую"},
               {value:"Длинное название локации и подписки, которое должно переноситься целиком",kind:"AmneziaWG",target:"Через VPN"},
               {value:"RU",kind:"GeoIP",target:"Напрямую",sourceRule:true,autoUpdate:true,updated:"Обновлено 17.12 23:50"}]
    }
    Item { Layout.fillHeight: true }
    }
})", QUrl("qrc:/mobile-order-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        window->setWidth(width); QTest::qWait(200);
        auto *list = findItem(window->contentItem(), "auditList"); QVERIFY(list);
        auto *view = findItem(window->contentItem(), "auditListView"); QVERIFY(view);
        auto *compactRow = findItem(window->contentItem(), "auditListSwipe_0"); QVERIFY(compactRow);
        QVERIFY(compactRow->height() <= 56);
        auto *sourceRow = findItem(window->contentItem(), "auditList_row_2"); QVERIFY(sourceRow);
        QQuickItem *autoUpdate = nullptr, *details = nullptr;
        for (auto *item : sourceRow->findChildren<QQuickItem *>()) {
            if (item->property("text") == QStringLiteral("Автообновление") && item->property("checked").isValid()) autoUpdate = item;
            if (item->property("text") == QStringLiteral("Обновлено 17.12 23:50")) details = item;
        }
        QVERIFY(autoUpdate && details); QVERIFY(sourceRow->height() <= 120);
        QVERIFY(autoUpdate->mapRectToScene(autoUpdate->boundingRect()).right() <= details->mapRectToScene(details->boundingRect()).left());
        QSignalSpy toggles(list, SIGNAL(cellToggled(int,QString,bool)));
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, autoUpdate->mapToScene(autoUpdate->boundingRect().center()).toPoint());
        QTRY_COMPARE(toggles.count(), 1); QCOMPARE(toggles.first().at(0).toInt(), 2); QVERIFY(!toggles.first().at(2).toBool());
        QVERIFY(!view->property("interactive").toBool());
        QVERIFY(list->property("columnAreaWidth").toReal() <= width);
        auto *title = findItem(window->contentItem(), "auditListMobileTitle_1"); QVERIFY(title);
        const auto bounds = title->mapRectToScene(title->boundingRect());
        QVERIFY(bounds.left() >= 0 && bounds.right() <= width);
        QVERIFY(title->property("contentHeight").toReal() > 20);
        auto *handle = findItem(window->contentItem(), "auditListDrag_1"); QVERIFY(handle);
        QSignalSpy moves(list, SIGNAL(moveRequested(int,int)));
        const auto from = handle->mapToScene(handle->boundingRect().center()).toPoint();
        const auto first = findItem(window->contentItem(), "auditListDrag_0"); QVERIFY(first);
        const auto to = first->mapToScene(first->boundingRect().center()).toPoint() - QPoint(0, 10);
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 12; ++step) {
            QTest::mouseMove(window, from + (to - from) * step / 12, 20);
        }
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, to);
        QTRY_COMPARE(moves.count(), 1); QCOMPARE(moves.first().at(0).toInt(), 1); QCOMPARE(moves.first().at(1).toInt(), -1);
        QSignalSpy removals(list, SIGNAL(removeRequested(int)));
        auto *row = findItem(window->contentItem(), "auditListSwipe_1"); QVERIFY(row);
        const auto swipeFrom = row->mapToScene(QPointF(row->width() * 0.65, row->height() / 2)).toPoint();
        const auto swipeTo = swipeFrom - QPoint(140, 0);
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, swipeFrom);
        for (int step = 1; step <= 10; ++step) QTest::mouseMove(window, swipeFrom + (swipeTo - swipeFrom) * step / 10, 20);
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, swipeTo);
        QTest::qWait(250);
        QCOMPARE(removals.count(), 0);
        auto *remove = findItem(window->contentItem(), "auditListDelete_1"); QVERIFY(remove && remove->isVisible());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, remove->mapToScene(remove->boundingRect().center()).toPoint());
        QTRY_COMPARE(removals.count(), 1); QCOMPARE(removals.first().at(0).toInt(), 1);
        QCOMPARE(warnings.count(), 0);
    }
    void dialogFitsKeyboardViewport() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", false}});
        engine.rootContext()->setContextProperty("PageController", QVariantMap{{"imeHeight", 0}, {"safeAreaTopMargin", 24}, {"safeAreaBottomMargin", 0}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 360; height: 640
    HopDialog {
        objectName: "auditDialog"; width: parent.width - 32
        title: "Добавление нового правила"; standardButtons: Dialog.Ok | Dialog.Cancel
        ScrollView {
            id: scroll; width: parent.width; height: Math.min(implicitHeight, parent.height)
            implicitHeight: fields.implicitHeight; contentWidth: availableWidth; clip: true
            ColumnLayout {
                id: fields; width: scroll.availableWidth
                Repeater { model: 8; HopTextField { Layout.fillWidth: true; placeholderText: "Правило" } }
            }
        }
    }
})", QUrl("qrc:/mobile-dialog-audit.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        auto *dialog = window->findChild<QObject *>("auditDialog"); QVERIFY(dialog);
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTest::qWait(200);
        engine.rootContext()->setContextProperty("PageController", QVariantMap{{"imeHeight", 300}, {"safeAreaTopMargin", 24}, {"safeAreaBottomMargin", 0}});
        QTest::qWait(100);
        QVERIFY(dialog->property("y").toReal() >= 24);
        QVERIFY(dialog->property("y").toReal() + dialog->property("height").toReal() <= 341);
        QVERIFY(dialog->property("availableHeight").toReal() > 0);
        window->setHeight(360);
        engine.rootContext()->setContextProperty("PageController", QVariantMap{{"imeHeight", 150}, {"safeAreaTopMargin", 24}, {"safeAreaBottomMargin", 0}});
        QTest::qWait(100);
        QVERIFY(dialog->property("y").toReal() + dialog->property("height").toReal() <= 211);
        QVERIFY(dialog->property("availableHeight").toReal() > 0);
        QCOMPARE(warnings.count(), 0);
    }
    void phoneLayout_data() {
        QTest::addColumn<int>("width"); QTest::addColumn<bool>("dark"); QTest::addColumn<bool>("empty");
        QTest::newRow("360-light") << 360 << false << false;
        QTest::newRow("390-light") << 390 << false << false;
        QTest::newRow("360-dark") << 360 << true << false;
        QTest::newRow("390-dark") << 390 << true << false;
        QTest::newRow("360-empty-light") << 360 << false << true;
        QTest::newRow("360-empty-dark") << 360 << true << true;
    }
    void phoneLayout() {
        QFETCH(int, width); QFETCH(bool, dark); QFETCH(bool, empty);
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", dark}});
        engine.rootContext()->setContextProperty("EmptyDashboard", empty);
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import Style 1.0
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 390; height: 844; color: HopStyle.background
    palette: HopStyle.palette
    Material.theme: AndroidAppearance.dark ? Material.Dark : Material.Light
    Material.accent: HopStyle.accent
    ListModel { id: sample; ListElement { serverId:"a"; name:"Amsterdam"; serviceId:"svc"; serviceName:"Demo VPN"; serverDescription:"VLESS / Reality"; isServerFromGatewayApi:false; isSubscriptionExpired:false; isSubscriptionExpiringSoon:false } }
    HopDashboard {
        anchors.fill: parent
        selectedServerId: EmptyDashboard ? "" : "a"; selectedServerName: "Demo VPN · Amsterdam"; selectedProtocol: "VLESS / Reality"
        subscriptionCount: EmptyDashboard ? 0 : 1; healthAvailable: true; locationsAvailable: true
        locationMarks: ({a:{serviceId:"svc",serviceName:"Demo VPN",available:true,country:"NL"}})
        healthStatuses: ({a:{state:"reachable",latencyMs:225}})
        serverModel: EmptyDashboard ? null : sample
    }
    HopCheckBox {
        visible: false
        wrapMode: Text.WordWrap
        text: "Собирать статистику по времени ответа локаций"
    }
    HopMobileNavigation {
        x: 16; y: 16
        labels: ["VPN", "Маршруты", "Локации", "Настройки", "О Hop"]
    }
})", QUrl("qrc:/android-material-test.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        window->setWidth(width); QTest::qWait(150);
        QCOMPARE(window->color(), QColor(dark ? "#0f1514" : "#f4fbf8"));
        const auto capture = qEnvironmentVariable("HOP_TEST_CAPTURE_DIR");
        if (!capture.isEmpty()) { QVERIFY(window->grabWindow().save(QDir(capture).filePath(QString("material-%1-%2%3.png").arg(width).arg(dark ? "dark" : "light").arg(empty ? "-empty" : "")))); }
        const QStringList names = empty ? QStringList{"hopEmptyAddButton", "hopEmptyRestoreButton", "hopMobileMenu"}
            : QStringList{"hopConnectButton", "hopAddButton", "hopMobileMenu", "hopServiceHeader_svc"};
        for (const auto &name : names) {
            auto *item = findItem(window->contentItem(), name); QVERIFY2(item, qPrintable(name));
            if (name == QStringLiteral("hopConnectButton") || name == QStringLiteral("hopEmptyAddButton")) {
                QVERIFY2(item->property("symbol").isValid(), "Android button selector was not applied");
                QVERIFY(item->property("emphasized").toBool());
                QVERIFY(!item->property("flat").toBool());
                const auto background = item->property("background").value<QQuickItem *>();
                QVERIFY(background);
                QCOMPARE(background->property("color").value<QColor>(), QColor(dark ? "#80d6b0" : "#006c4e"));
                const auto content = item->property("contentItem").value<QQuickItem *>(); QVERIFY(content);
                const auto luminance = [](QColor color) {
                    const auto channel = [](double value) { return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
                    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF()) + 0.0722 * channel(color.blueF());
                };
                const auto foreground = content->property("color").value<QColor>();
                QVERIFY(foreground.isValid());
                const auto a = luminance(foreground);
                const auto b = luminance(background->property("color").value<QColor>());
                QVERIFY2((qMax(a, b) + 0.05) / (qMin(a, b) + 0.05) >= 4.5, "Primary button text lacks contrast");
            }
            const auto bounds = item->mapRectToScene(item->boundingRect());
            QVERIFY2(bounds.left() >= 0 && bounds.right() <= width + 1,
                qPrintable(QString("%1: x=%2 width=%3").arg(name).arg(bounds.left()).arg(bounds.width())));
            QVERIFY2(bounds.height() >= 48, qPrintable(name));
            if (name == "hopAddButton") {
                QCOMPARE(item->property("symbol").toString(), QStringLiteral("add"));
                QVERIFY(item->property("symbolSize").toReal() >= 24);
            }
            QVERIFY2(bounds.bottom() <= window->height(), qPrintable(name));
        }
        if (!empty) {
            auto *dashboard = findItem(window->contentItem(), QStringLiteral("hopDashboard")); QVERIFY(dashboard);
            dashboard->setProperty("trafficRates", QVariantMap{{"vpnDown", 2.5}, {"vpnUp", 1.25}, {"directDown", 0.5}, {"directUp", 0.25}});
            dashboard->setProperty("connected", true);
            auto *rates = findItem(window->contentItem(), QStringLiteral("hopTrafficRates")); QVERIFY(rates);
            QTRY_VERIFY(rates->isVisible());
            QVERIFY(!rates->property("text").toString().contains(QStringLiteral("—")));
            auto *toggle = findItem(window->contentItem(), QStringLiteral("hopServiceTitle_svc"));
            QVERIFY(toggle);
            if (auto *row = findItem(window->contentItem(), QStringLiteral("hopLocationRow_0"))) { QVERIFY(!row->isVisible()); }
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, toggle->mapToScene(toggle->boundingRect().center()).toPoint());
            QTRY_VERIFY(findItem(window->contentItem(), QStringLiteral("hopLocationRow_0"))
                && findItem(window->contentItem(), QStringLiteral("hopLocationRow_0"))->isVisible());
        }
        auto *menuButton = findItem(window->contentItem(), QStringLiteral("hopMobileMenu"));
        QVERIFY(menuButton);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, menuButton->mapToScene(menuButton->boundingRect().center()).toPoint());
        for (int i = 0; i < 5; ++i) {
            QTRY_VERIFY(findItem(window->contentItem(), QStringLiteral("hopMobileTab_%1").arg(i)));
        }
        QCOMPARE(warnings.count(), 0);
    }
    void restoreDialog() {
        QQmlApplicationEngine engine;
        QQmlFileSelector selector(&engine); selector.setExtraSelectors({"android"});
        engine.addImportPath("qrc:/ui/qml/Modules/");
        engine.rootContext()->setContextProperty("AndroidAppearance", QVariantMap{{"dark", true}});
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadData(R"(
import QtQuick
import QtQuick.Controls
import Style 1.0
import "qrc:/ui/qml/Components"
ApplicationWindow {
    visible: true; width: 360; height: 844; color: HopStyle.background
    HopDialog {
        objectName: "restoreDialog"; anchors.centerIn: parent
        width: parent.width - 32; modal: true
        title: "Восстановить настройки?"
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label { width: parent.width; text: "Текущие настройки Hop будут заменены данными резервной копии."; wrapMode: Text.WordWrap; color: HopStyle.text }
    }
})", QUrl("qrc:/android-dialog-test.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        const auto cleanup = qScopeGuard([&engine]() { qDeleteAll(engine.rootObjects()); });
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()); QVERIFY(window);
        auto *dialog = window->findChild<QObject *>("restoreDialog"); QVERIFY(dialog);
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTest::qWait(250);
        auto *header = dialog->property("header").value<QQuickItem *>(); QVERIFY(header);
        auto *title = header->findChild<QQuickItem *>("hopDialogTitle"); QVERIFY(title);
        QVERIFY(title->property("contentWidth").toReal() <= title->width() + 1);
        QVERIFY(header->height() >= title->height() + 40);
        const auto capture = qEnvironmentVariable("HOP_TEST_CAPTURE_DIR");
        if (!capture.isEmpty()) { QVERIFY(window->grabWindow().save(QDir(capture).filePath("material-restore-dialog.png"))); }
        QSignalSpy accepted(dialog, SIGNAL(accepted()));
        QVERIFY(QMetaObject::invokeMethod(dialog, "accept"));
        QCOMPARE(accepted.count(), 1);
        QCOMPARE(warnings.count(), 0);
    }
};

int main(int argc, char **argv) {
    QGuiApplication application(argc, argv);
    QQuickStyle::setStyle("Material");
    const auto fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/pt-root-ui_vf.ttf"));
    const auto families = QFontDatabase::applicationFontFamilies(fontId);
    if (!families.isEmpty()) {
        QFont::insertSubstitution(QStringLiteral("Roboto"), families.first());
        application.setFont(QFont(families.first(), 10));
    }
    AndroidMaterialTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "testAndroidMaterial.moc"
