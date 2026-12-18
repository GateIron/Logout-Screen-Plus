// SPDX-FileCopyrightText: 2026 GateIron, LLC
// SPDX-License-Identifier: GPL-2.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtTest
import com.gateiron.logoutscreenplus as LSP

// The screen in each layout, against the fake greeter (harness and the
// greeter's context properties come from screentest.cpp).
TestCase {
    id: test

    name: "Screen"
    width: 1920
    height: 1080
    visible: true
    when: windowShown

    property var screen
    property var platform

    readonly property int ctrlAltDel: ShutdownType.ShutdownTypeDefault
    readonly property int fromLogOut: ShutdownType.ShutdownTypeNone
    readonly property int fromRestart: ShutdownType.ShutdownTypeReboot
    readonly property int fromShutDown: ShutdownType.ShutdownTypeHalt

    Component {
        id: spy
        SignalSpy {}
    }

    // A second monitor's window, as the greeter opens one per monitor.
    Component {
        id: secondMonitor
        Window {
            x: harness.secondScreen.geometry.x
            y: harness.secondScreen.geometry.y
            width: 1280
            height: 800
            visible: true
        }
    }

    function init_data() {
        return [
            { tag: "Windows Inspired", layout: LSP.Layout.WindowsInspired },
            { tag: "Side by Side", layout: LSP.Layout.SideBySide },
            { tag: "CachyOS Inspired", layout: LSP.Layout.CachyOSInspired }
        ];
    }

    function init() {
        failOnWarning(/.*/);
        harness.setGreeter(ctrlAltDel, true);
        harness.setGreeterValue("softwareUpdatePending", false);
        harness.writeSettings("[Actions]\nShowChangePassword=true\nShowSystemMonitor=true\n");
    }

    function cleanup() {
        if (screen) {
            screen.destroy();
            screen = null;
            wait(0);
        }
        if (platform) {
            platform.destroy();
            platform = null;
        }
    }

    // Opens the screen as the greeter would, with the layout the test runs
    // in, unless layout is undefined (then the setting chooses).
    function open(layout, platformProperties) {
        platform = createTemporaryObject(Qt.createComponent(harness.fakePlatformUrl), test, platformProperties ?? {});
        const properties = { width: test.width, height: test.height, platform: platform };
        if (layout !== undefined) {
            properties.layout = layout;
        }
        const component = Qt.createComponent(harness.screenUrl);
        verify(component.status === Component.Ready, component.errorString());
        screen = component.createObject(test, properties);
        verify(screen);
        // As the greeter's own window is: the shortcuts work only then.
        test.Window.window.requestActivate();
        tryVerify(() => test.Window.window.active);
        waitForRendering(screen);
        return screen;
    }

    function action(key) {
        return findChild(screen, "action-" + key);
    }

    function offered(key) {
        const item = action(key);
        return item !== null && item.visible;
    }

    function signalSpy(signalName) {
        return createTemporaryObject(spy, test, { target: screen, signalName: signalName });
    }

    function test_offersWhatTheMachineOffers(data) {
        open(data.layout);
        for (const key of ["lock", "logout", "password", "monitor", "sleep", "hibernate", "restart", "shutdown", "firmware", "configure", "cancel"]) {
            verify(offered(key), key);
        }
    }

    function test_offersNothingTheMachineDoesNot(data) {
        harness.setGreeter(ctrlAltDel, false);
        open(data.layout, { canLock: false, canChangePassword: false, canOpenSystemMonitor: false, canRestartToFirmware: false, canOpenSettings: false });
        for (const key of ["lock", "logout", "password", "monitor", "sleep", "hibernate", "restart", "shutdown", "firmware", "configure"]) {
            verify(!offered(key), key);
        }
        verify(offered("cancel"));
    }

    function test_hibernateOnlyWhenOffered(data) {
        harness.setGreeterMapValue("spdMethods", "HibernateState", false);
        open(data.layout);
        verify(!offered("hibernate"));
        verify(offered("sleep"));
    }

    function test_restartToUefiOnlyOnUefi(data) {
        harness.setGreeterValue("isUefi", false);
        open(data.layout);
        verify(!offered("firmware"));
        verify(offered("restart"));
    }

    function test_lockReadsLockWithoutSwitching(data) {
        open(data.layout, { canSwitchUser: false });
        compare(action("lock").text, "Lock");
    }

    function test_updatePendingOffersBoth(data) {
        harness.setGreeterValue("softwareUpdatePending", true);
        open(data.layout);
        compare(action("restart").text, "Install Updates and Restart");
        verify(offered("restartPlain"));
        verify(offered("shutdownPlain"));
    }

    function test_enterRunsThePreselectedAction(data) {
        open(data.layout);
        const lock = signalSpy("lockScreenRequested");
        verify(action("lock").activeFocus);
        keyClick(Qt.Key_Return);
        tryCompare(lock, "count", 1);
    }

    function test_spaceRunsThePreselectedAction(data) {
        open(data.layout);
        const lock = signalSpy("lockScreenRequested");
        keyClick(Qt.Key_Space);
        tryCompare(lock, "count", 1);
    }

    function test_acceleratorMarksLeaveTheWords(data) {
        open(data.layout);
        const button = action("logout");
        compare(button.label, "Log Out");
        button.entry = { key: "logout", text: "ログアウト(&L)", icon: "" };
        compare(button.label, "ログアウト");
        button.entry = { key: "logout", text: "Q&&A", icon: "" };
        compare(button.label, "Q&A");
    }

    function test_showsWhatDidNotWork(data) {
        open(data.layout);
        const cancel = signalSpy("cancelRequested");
        mouseClick(action("monitor"));
        platform.failed("System Monitor is not installed");
        const failure = findChild(screen, "failure");
        verify(failure && failure.visible);
        verify(failure.text.includes("System Monitor is not installed"));
        compare(cancel.count, 0);
        verify(offered("monitor"));
    }

    function test_noCountdownForAnActionNotOffered(data) {
        harness.writeSettings("[General]\nCountdown=1\n");
        harness.setGreeter(fromRestart, true);
        harness.setGreeterValue("maysd", false);
        open(data.layout);
        const lock = signalSpy("lockScreenRequested");
        const reboot = signalSpy("rebootRequested");
        const update = signalSpy("rebootUpdateRequested");
        wait(1500);
        compare(lock.count + reboot.count + update.count, 0);
    }

    function test_controlsFollowTheActiveMonitor(data) {
        open(data.layout);
        // No parent: a window made inside the test's would be its transient
        // child, which a monitor's window is not.
        const window = createTemporaryObject(secondMonitor, null);
        verify(harness.secondScreen);
        compare(window.screen.name, harness.secondScreen.name);
        const second = Qt.createComponent(harness.screenUrl).createObject(window.contentItem, {
            width: window.width, height: window.height, layout: data.layout, platform: platform
        });
        verify(second);
        const controls = findChild(screen, "action-lock").controls;
        verify(controls.parent === screen);

        verify(harness.activate(window));
        tryVerify(() => controls.parent === second);
        verify(controls.activeFocus);

        const cancel = createTemporaryObject(spy, test, { target: second, signalName: "cancelRequested" });
        harness.keyClick(window, Qt.Key_Escape);
        compare(cancel.count, 1);
        second.destroy();
    }

    function test_escapeCloses(data) {
        open(data.layout);
        const cancel = signalSpy("cancelRequested");
        keyClick(Qt.Key_Escape);
        compare(cancel.count, 1);
    }

    function test_keyboardReachesEveryAction(data) {
        open(data.layout);
        const reached = new Set();
        for (let i = 0; i < 30; ++i) {
            const focused = test.Window.window.activeFocusItem;
            verify(focused);
            reached.add(focused.objectName);
            keyClick(Qt.Key_Down);
        }
        for (const key of ["lock", "logout", "password", "monitor", "sleep", "hibernate", "restart", "shutdown", "firmware", "configure", "cancel"]) {
            verify(reached.has("action-" + key), key);
        }
        reached.clear();
        for (let i = 0; i < 30; ++i) {
            reached.add(test.Window.window.activeFocusItem.objectName);
            keyClick(Qt.Key_Up);
        }
        verify(reached.has("action-firmware") && reached.has("action-lock"));
    }

    function test_countdownRunsTheChosenAction(data) {
        harness.writeSettings("[General]\nCountdown=1\n");
        harness.setGreeter(fromShutDown, true);
        harness.setGreeterValue("softwareUpdatePending", false);
        const opened = open(data.layout);
        const halt = signalSpy("haltRequested");
        verify(action("shutdown").activeFocus);
        halt.wait(3000);
        compare(halt.count, 1);
        verify(opened);
    }

    function test_anyKeyStopsTheCountdown(data) {
        harness.writeSettings("[General]\nCountdown=1\n");
        harness.setGreeter(fromRestart, true);
        open(data.layout);
        const reboot = signalSpy("rebootUpdateRequested");
        const plainReboot = signalSpy("rebootRequested");
        keyClick(Qt.Key_Shift);
        wait(1500);
        compare(reboot.count + plainReboot.count, 0);
    }

    function test_fromTheLauncherWithoutCountdown(data) {
        harness.writeSettings("[General]\nCountdown=0\n");
        harness.setGreeter(fromLogOut, true);
        open(data.layout);
        const logout = signalSpy("logoutRequested");
        verify(action("logout").activeFocus);
        wait(1500);
        compare(logout.count, 0);
    }

    function test_eachActionRequestsItsOwn(data) {
        const expected = [
            ["logout", "logoutRequested"],
            ["sleep", "suspendRequested"],
            ["hibernate", "suspendRequested"],
            ["restart", "rebootRequested"],
            ["shutdown", "haltRequested"],
            ["cancel", "cancelRequested"]
        ];
        for (const [key, signalName] of expected) {
            open(data.layout);
            const requested = signalSpy(signalName);
            mouseClick(action(key));
            compare(requested.count, 1, key);
            if (key === "sleep" || key === "hibernate") {
                compare(requested.signalArguments[0][0], key === "sleep" ? 2 : 4);
            }
            cleanup();
        }
    }

    function test_toolsGoThroughThePlatform(data) {
        open(data.layout);
        mouseClick(action("password"));
        mouseClick(action("monitor"));
        mouseClick(action("firmware"));
        mouseClick(action("configure"));
        compare(platform.calls, ["changePassword", "openSystemMonitor", "restartToFirmware", "openSettings"]);

        const reboot = signalSpy("rebootRequested");
        platform.readyToRestart();
        compare(reboot.count, 1);
        const cancel = signalSpy("cancelRequested");
        platform.launched();
        compare(cancel.count, 1);
    }

    function test_honoursEachShowSetting(data) {
        const settings = [
            ["ShowRestartToFirmware", "firmware"],
            ["ShowChangePassword", "password"],
            ["ShowSystemMonitor", "monitor"]
        ];
        for (const [setting, key] of settings) {
            harness.writeSettings("[Actions]\nShowChangePassword=true\nShowSystemMonitor=true\n" + setting + "=false\n");
            open(data.layout);
            verify(!offered(key), setting);
            for (const [, other] of settings) {
                if (other !== key) {
                    verify(offered(other), setting + " hid " + other);
                }
            }
            cleanup();
        }
    }

    // The gear is its icon alone, its words a tooltip and its name to a
    // screen reader, on Cancel's row at the right.
    function test_gearBesideCancel(data) {
        open(data.layout);
        const gear = action("configure");
        const cancel = action("cancel");
        compare(gear.display, AbstractButton.IconOnly);
        compare(gear.Accessible.name, "Logout Screen Plus Settings");
        const gearCentre = gear.mapToItem(screen, 0, gear.height / 2);
        const cancelCentre = cancel.mapToItem(screen, 0, cancel.height / 2);
        fuzzyCompare(gearCentre.y, cancelCentre.y, 1);
        verify(gear.mapToItem(screen, 0, 0).x > cancel.mapToItem(screen, cancel.width, 0).x);
        verify(!gear.activeFocus);
    }

    function test_passwordAndMonitorOffByDefault(data) {
        harness.writeSettings("");
        open(data.layout);
        verify(!offered("password"));
        verify(!offered("monitor"));
    }

    function test_honoursCountdownLength(data) {
        harness.writeSettings("[General]\nCountdown=3\n");
        harness.setGreeter(fromLogOut, true);
        open(data.layout);
        const logout = signalSpy("logoutRequested");
        wait(1500);
        compare(logout.count, 0);
        logout.wait(3000);
        compare(logout.count, 1);
    }

    function test_unofferedFallbackFallsFurther(data) {
        harness.writeSettings("[General]\nDefaultAction=Sleep\n");
        harness.setGreeterMapValue("spdMethods", "SuspendState", false);
        open(data.layout, { canLock: false });
        verify(action("logout").activeFocus);
    }

    function test_honoursDefaultAction(data) {
        harness.writeSettings("[General]\nDefaultAction=Restart\n");
        open(data.layout);
        verify(action("restart").activeFocus);
    }

    function test_unofferedDefaultFallsBackToLock(data) {
        harness.writeSettings("[General]\nDefaultAction=Hibernate\n");
        harness.setGreeterMapValue("spdMethods", "HibernateState", false);
        open(data.layout);
        verify(action("lock").activeFocus);
    }

    function test_honoursLayoutSetting(data) {
        const names = ["WindowsInspired", "SideBySide", "CachyOSInspired"];
        harness.writeSettings("[General]\nLayout=" + names[data.layout] + "\n");
        open(undefined);
        compare(screen.layout, data.layout);
        verify(findChild(screen, names[data.layout]));
    }
}
