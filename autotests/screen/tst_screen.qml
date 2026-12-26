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

    property var screen
    property var platform
    // The screen's controls. ControlsOwner gives them as an Item, so the
    // linter would find none of the properties of Controls on them.
    readonly property var controls: LSP.ControlsOwner.controls

    readonly property int ctrlAltDel: ShutdownType.ShutdownTypeDefault
    readonly property int fromLogOut: ShutdownType.ShutdownTypeNone
    readonly property int fromRestart: ShutdownType.ShutdownTypeReboot
    readonly property int fromShutDown: ShutdownType.ShutdownTypeHalt

    name: "Screen"
    width: 1920
    height: 1080
    visible: true
    when: windowShown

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
        harness.setRightToLeft(false);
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

    // The screen's controls, with the countdown ticking every 20 ms.
    function fastCountdown() {
        test.controls.tickInterval = 20;
        return test.controls;
    }

    // Every text the screen shows.
    function shownTexts(item) {
        if (!item.visible) {
            return [];
        }
        const own = typeof item.text === "string" && item.text !== "" ? [item.text] : [];
        return own.concat(...item.children.map(child => shownTexts(child)));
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
        for (const key of ["lock", "switchUser", "logout", "password", "monitor", "sleep", "hibernate", "restart", "shutdown", "firmware", "configure", "cancel"]) {
            verify(offered(key), key);
        }
    }

    function test_offersNothingTheMachineDoesNot(data) {
        harness.setGreeter(ctrlAltDel, false);
        open(data.layout, { canLock: false, canChangePassword: false, canOpenSystemMonitor: false, canRestartToFirmware: false, canOpenSettings: false });
        for (const key of ["lock", "switchUser", "logout", "password", "monitor", "sleep", "hibernate", "restart", "shutdown", "firmware", "configure"]) {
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

    function test_noSwitchingWhereNotOffered(data) {
        open(data.layout, { canSwitchUser: false });
        compare(action("lock").text, "Lock");
        verify(!offered("switchUser"));
    }

    // Windows' order: Ctrl+Alt+Del, then Down or Tab from Lock, has to switch
    // user and never log out.
    function test_switchUserComesNextAfterLock_data() {
        const rows = [];
        for (const row of init_data()) {
            rows.push({ tag: row.tag + ", Down", layout: row.layout, key: Qt.Key_Down });
            rows.push({ tag: row.tag + ", Tab", layout: row.layout, key: Qt.Key_Tab });
        }
        return rows;
    }

    function test_switchUserComesNextAfterLock(data) {
        open(data.layout);
        compare(test.controls.actions.session.map(entry => entry.key), ["lock", "switchUser", "logout"]);
        verify(action("lock").activeFocus);
        keyClick(data.key);
        verify(action("switchUser").activeFocus);
    }

    function test_switchUserGoesThroughThePlatform(data) {
        open(data.layout);
        const cancel = signalSpy("cancelRequested");
        const lock = signalSpy("lockScreenRequested");
        const logOut = signalSpy("logoutRequested");
        mouseClick(action("switchUser"));
        compare(platform.calls, ["switchUser"]);
        // The greeter stays until the login screen is up.
        compare(cancel.count, 0);
        platform.switchedToGreeter();
        compare(cancel.count, 1);
        compare(lock.count + logOut.count, 0);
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
        const controls = fastCountdown();
        const lock = signalSpy("lockScreenRequested");
        const reboot = signalSpy("rebootRequested");
        const update = signalSpy("rebootUpdateRequested");
        verify(!controls.countingDown);
        wait(100);
        compare(lock.count + reboot.count + update.count, 0);
    }

    function test_controlsFollowTheActiveMonitor(data) {
        open(data.layout);
        const controls = findChild(screen, "action-lock").controls;
        verify(controls.parent === screen);

        const second = openSecond(data.layout);
        verify(second.controls === controls);
        compare(second.window.screen.name, harness.secondScreen.name);
        verify(controls.activeFocus);

        const cancel = createTemporaryObject(spy, test, { target: second.screen, signalName: "cancelRequested" });
        harness.keyClick(second.window, Qt.Key_Escape);
        compare(cancel.count, 1);
        second.screen.destroy();
    }

    // Opens the screen on a second monitor, as the greeter does when there
    // is one, and moves the controls there.
    function openSecond(layout) {
        // No parent: a window made inside the test's would be its transient
        // child, which a monitor's window is not.
        const window = createTemporaryObject(secondMonitor, null);
        verify(harness.secondScreen);
        const second = Qt.createComponent(harness.screenUrl).createObject(window.contentItem, {
            width: window.width, height: window.height, layout: layout, platform: platform
        });
        verify(second);
        verify(harness.activate(window));
        const controls = LSP.ControlsOwner.controls;
        tryVerify(() => controls.parent === second);
        return { window: window, screen: second, controls: controls };
    }

    // The first monitor's screen made the controls; unplugging it while they
    // are shown on another leaves them there, working, as they were.
    function test_controlsOutliveTheirFirstMonitor(data) {
        open(data.layout);
        const second = openSecond(data.layout);
        second.controls.failure = "still here";

        screen.destroy();
        screen = null;
        wait(0);
        verify(second.controls === LSP.ControlsOwner.controls);
        verify(second.controls.parent === second.screen);
        compare(second.controls.greeter, second.screen.greeter);
        compare(second.controls.failure, "still here");

        const lock = createTemporaryObject(spy, test, { target: second.screen, signalName: "lockScreenRequested" });
        mouseClick(findChild(second.screen, "action-lock"));
        compare(lock.count, 1);
        second.screen.destroy();
        wait(0);
    }

    // Unplugging the monitor in use moves the controls to one still shown,
    // as they were, with the keyboard.
    function test_controlsMoveOnWhenTheirMonitorGoes(data) {
        open(data.layout);
        const second = openSecond(data.layout);
        second.controls.failure = "still here";

        second.screen.destroy();
        wait(0);
        verify(second.controls === LSP.ControlsOwner.controls);
        verify(second.controls.parent === screen);
        compare(second.controls.greeter, screen.greeter);
        compare(second.controls.failure, "still here");
        tryVerify(() => second.controls.activeFocus);
        const lock = signalSpy("lockScreenRequested");
        mouseClick(action("lock"));
        compare(lock.count, 1);
    }

    function test_controlsGoWithTheLastScreen(data) {
        open(data.layout);
        verify(LSP.ControlsOwner.controls);
        screen.destroy();
        screen = null;
        wait(0);
        verify(LSP.ControlsOwner.controls === null);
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
        for (const key of ["lock", "switchUser", "logout", "password", "monitor", "sleep", "hibernate", "restart", "shutdown", "firmware", "configure", "cancel"]) {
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
        open(data.layout);
        fastCountdown();
        const halt = signalSpy("haltRequested");
        verify(action("shutdown").activeFocus);
        tryCompare(halt, "count", 1);
    }

    // Which of the two the countdown runs decides whether updates install.
    function test_countdownInstallsPendingUpdates_data() {
        const rows = [];
        for (const row of init_data()) {
            rows.push({ tag: row.tag + ", Restart", layout: row.layout, request: fromRestart, signalName: "rebootUpdateRequested", plain: "rebootRequested" });
            rows.push({ tag: row.tag + ", Shut Down", layout: row.layout, request: fromShutDown, signalName: "haltUpdateRequested", plain: "haltRequested" });
        }
        return rows;
    }

    function test_countdownInstallsPendingUpdates(data) {
        harness.writeSettings("[General]\nCountdown=1\n");
        harness.setGreeter(data.request, true);
        harness.setGreeterValue("softwareUpdatePending", true);
        open(data.layout);
        const update = signalSpy(data.signalName);
        const plain = signalSpy(data.plain);
        fastCountdown();
        tryCompare(update, "count", 1);
        compare(plain.count, 0);
    }

    // Left and Right go the way the screen reads, both ways round.
    function test_arrowsFollowTheReadingDirection_data() {
        const rows = [];
        for (const row of init_data()) {
            rows.push({ tag: row.tag, layout: row.layout, rightToLeft: false });
            rows.push({ tag: row.tag + ", right to left", layout: row.layout, rightToLeft: true });
        }
        return rows;
    }

    function test_arrowsFollowTheReadingDirection(data) {
        harness.setRightToLeft(data.rightToLeft);
        open(data.layout);
        const restart = action("restart");
        restart.forceActiveFocus();
        keyClick(Qt.Key_Left);
        compare(test.Window.window.activeFocusItem, restart.nextItemInFocusChain(data.rightToLeft));
        restart.forceActiveFocus();
        keyClick(Qt.Key_Right);
        compare(test.Window.window.activeFocusItem, restart.nextItemInFocusChain(!data.rightToLeft));
    }

    function test_anyKeyStopsTheCountdown(data) {
        harness.writeSettings("[General]\nCountdown=1\n");
        harness.setGreeter(fromRestart, true);
        open(data.layout);
        const controls = fastCountdown();
        const reboot = signalSpy("rebootUpdateRequested");
        const plainReboot = signalSpy("rebootRequested");
        keyClick(Qt.Key_Shift);
        verify(!controls.countingDown);
        // And stays stopped when anything the countdown depends on changes
        // after, as the settings can while the screen is up.
        controls.settings.countdown = 2;
        verify(!controls.countingDown);
        wait(100);
        compare(reboot.count + plainReboot.count, 0);
    }

    function test_fromTheLauncherWithoutCountdown(data) {
        harness.writeSettings("[General]\nCountdown=0\n");
        harness.setGreeter(fromLogOut, true);
        open(data.layout);
        const controls = fastCountdown();
        const logout = signalSpy("logoutRequested");
        verify(action("logout").activeFocus);
        verify(!controls.countingDown);
        wait(100);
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

    // With an update pending, each restart and shut down asks for its own:
    // these decide whether the updates install.
    function test_updateVariantsRequestTheirOwn(data) {
        const expected = [
            ["restart", "rebootUpdateRequested", "Install Updates and Restart"],
            ["restartPlain", "rebootRequested", "Restart"],
            ["shutdown", "haltUpdateRequested", "Install Updates and Shut Down"],
            ["shutdownPlain", "haltRequested", "Shut Down"]
        ];
        const others = ["rebootUpdateRequested", "rebootRequested", "haltUpdateRequested", "haltRequested"];
        for (const [key, signalName, label] of expected) {
            harness.setGreeterValue("softwareUpdatePending", true);
            open(data.layout);
            compare(action(key).label, label);
            const spies = others.map(name => signalSpy(name));
            mouseClick(action(key));
            for (const spy of spies) {
                compare(spy.count, spy.signalName === signalName ? 1 : 0, key + ": " + spy.signalName);
            }
            cleanup();
        }
    }

    // A restart into the firmware cancelled on its way (an app's unsaved
    // work) leaves logind's flag set; the notice offers to undo it.
    function test_undoesARestartToFirmware(data) {
        harness.setGreeterValue("rebootToFirmwareSetup", true);
        open(data.layout);
        const undo = action("undoFirmware");
        verify(undo && undo.visible);
        verify(shownTexts(screen).some(text => text.includes("UEFI firmware settings")));
        // Beside the notice it undoes.
        verify(undo.parent.parent.children[0].text.includes("UEFI firmware settings"));
        mouseClick(undo);
        compare(platform.calls, ["undoRestartToFirmware"]);
        // Until logind has done it, the notice stays.
        verify(undo.visible);

        platform.restartToFirmwareUndone();
        tryVerify(() => findChild(screen, "action-undoFirmware") === null);
        verify(!shownTexts(screen).some(text => text.includes("UEFI firmware settings")));
        // The keyboard is back on the preselected action, not lost with Undo.
        verify(action("lock").activeFocus);
        keyClick(Qt.Key_Down);
        verify(test.Window.window.activeFocusItem.objectName.startsWith("action-"));
        verify(!action("lock").activeFocus);
    }

    // Undo beside a countdown: a click across a tick still counts.
    function test_undoTakesAClickAcrossATick(data) {
        harness.setGreeter(fromRestart, true);
        harness.setGreeterValue("rebootToFirmwareSetup", true);
        open(data.layout);
        verify(test.controls.countingDown);
        const undo = action("undoFirmware");
        mousePress(undo);
        test.controls.remaining -= 1;
        verify(action("undoFirmware") === undo);
        mouseRelease(undo);
        compare(platform.calls, ["undoRestartToFirmware"]);
    }

    // A boot loader entry that leads to the firmware is not logind's flag:
    // clearing the flag would change nothing.
    function test_noUndoForABootLoaderEntry(data) {
        harness.setGreeterValue("rebootToFirmwareSetup", true);
        open(data.layout, { canUndoRestartToFirmware: false });
        verify(!offered("undoFirmware"));
    }

    function test_undoHasAFullName(data) {
        harness.setGreeterValue("rebootToFirmwareSetup", true);
        open(data.layout);
        compare(action("undoFirmware").Accessible.name, "Undo the restart into the firmware settings");
        compare(action("lock").Accessible.name, action("lock").label);
    }

    readonly property var saferUpdate: ({ who: "SaferUpdate", why: "Installing updates" })

    // A program's logind lock keeps the machine from shutting down: the
    // screen says who and why, rather than asking the greeter for what
    // logind would refuse with nothing shown.
    function test_showsWhatHoldsOffAShutdown(data) {
        open(data.layout, { shutdownHolders: [saferUpdate] });
        const halt = signalSpy("haltRequested");
        verify(!offered("whenFinished"));
        mouseClick(action("shutdown"));
        compare(halt.count, 0);
        const texts = shownTexts(screen);
        verify(texts.includes("The computer cannot shut down or restart until this program finishes:"));
        verify(texts.includes("SaferUpdate: Installing updates"));
        const whenFinished = action("whenFinished");
        compare(whenFinished.label, "Shut Down When Finished");
        tryVerify(() => whenFinished.activeFocus);
        // Who and why, for a screen reader on the button.
        compare(whenFinished.Accessible.description, "The computer cannot shut down or restart until this program finishes:\nSaferUpdate: Installing updates");

        // What logind does not hold off still goes ahead.
        const logOut = signalSpy("logoutRequested");
        mouseClick(action("logout"));
        compare(logOut.count, 1);
    }

    function test_namesEveryHolder(data) {
        open(data.layout, { sleepHolders: [saferUpdate, { who: "Disc Burner", why: "" }, { who: "", why: "" }] });
        mouseClick(action("sleep"));
        const texts = shownTexts(screen);
        verify(texts.includes("The computer cannot sleep or hibernate until these 3 programs finish:"));
        verify(texts.includes("SaferUpdate: Installing updates"));
        verify(texts.includes("Disc Burner"));
        verify(texts.includes("Unnamed program"));
        compare(action("whenFinished").label, "Sleep When Finished");
    }

    function test_actsWhenFinished_data() {
        const rows = [];
        for (const row of init_data()) {
            for (const [key, holders, signalName, label, waitingText] of [
                ["restart", "shutdownHolders", "rebootRequested", "Restart When Finished", "The computer will restart when this program finishes:"],
                ["shutdown", "shutdownHolders", "haltRequested", "Shut Down When Finished", "The computer will shut down when this program finishes:"],
                ["sleep", "sleepHolders", "suspendRequested", "Sleep When Finished", "The computer will sleep when this program finishes:"],
                ["hibernate", "sleepHolders", "suspendRequested", "Hibernate When Finished", "The computer will hibernate when this program finishes:"]
            ]) {
                rows.push({ tag: row.tag + ", " + key, layout: row.layout, key: key, holders: holders, signalName: signalName, label: label, waitingText: waitingText });
            }
        }
        return rows;
    }

    function test_actsWhenFinished(data) {
        open(data.layout, { [data.holders]: [saferUpdate] });
        const requested = signalSpy(data.signalName);
        mouseClick(action(data.key));
        compare(action("whenFinished").label, data.label);
        mouseClick(action("whenFinished"));
        verify(shownTexts(screen).includes(data.waitingText));
        verify(!offered("whenFinished"));
        tryVerify(() => action("cancelWaiting").activeFocus);
        compare(requested.count, 0);

        // One of two holders going is not the end of the wait, and the
        // keyboard stays with Cancel Waiting.
        platform[data.holders] = [saferUpdate, saferUpdate];
        verify(action("cancelWaiting").activeFocus);
        // Nor is asking again.
        mouseClick(action(data.key));
        verify(offered("cancelWaiting"));
        compare(requested.count, 0);
        platform[data.holders] = [];
        compare(requested.count, 1);
    }

    // Undo, beside its own notice, leaves the wait for a restart alone.
    function test_undoLeavesAWait(data) {
        harness.setGreeterValue("rebootToFirmwareSetup", true);
        open(data.layout, { shutdownHolders: [saferUpdate] });
        const reboot = signalSpy("rebootRequested");
        mouseClick(action("restart"));
        mouseClick(action("whenFinished"));
        mouseClick(action("undoFirmware"));
        compare(platform.calls, ["undoRestartToFirmware"]);
        verify(offered("cancelWaiting"));
        platform.shutdownHolders = [];
        compare(reboot.count, 1);
    }

    // A program taking a lock during the launcher's countdown pauses it, and
    // releasing it lets the countdown go on where it was.
    function test_countdownPausesWhileHeldOff(data) {
        harness.writeSettings("[General]\nCountdown=30\n");
        harness.setGreeter(fromShutDown, true);
        harness.setGreeterValue("softwareUpdatePending", false);
        open(data.layout);
        const controls = fastCountdown();
        tryVerify(() => controls.remaining < 30);
        platform.shutdownHolders = [saferUpdate];
        verify(!controls.countingDown);
        const remaining = controls.remaining;
        wait(100);
        compare(controls.remaining, remaining);
        tryVerify(() => action("whenFinished").activeFocus);
        platform.shutdownHolders = [];
        verify(controls.countingDown);
        compare(controls.remaining, remaining);
    }

    // What a program calls itself is shown as it is, never as markup.
    function test_holdersAreShownAsTheyAre(data) {
        open(data.layout, { shutdownHolders: [{ who: "<b>Updater</b>", why: "<img src='x'>" }] });
        mouseClick(action("shutdown"));
        const label = findChild(screen, "holder");
        compare(label.text, "<b>Updater</b>: <img src='x'>");
        compare(label.textFormat, Text.PlainText);
    }

    // The restart into the firmware waits too, and sets logind's flag only then.
    function test_restartsToFirmwareWhenFinished(data) {
        open(data.layout, { shutdownHolders: [saferUpdate] });
        mouseClick(action("firmware"));
        compare(platform.calls, []);
        mouseClick(action("whenFinished"));
        platform.shutdownHolders = [];
        compare(platform.calls, ["restartToFirmware"]);
    }

    function test_cancelsWaiting(data) {
        open(data.layout, { shutdownHolders: [saferUpdate] });
        const halt = signalSpy("haltRequested");
        mouseClick(action("shutdown"));
        mouseClick(action("whenFinished"));
        tryVerify(() => action("cancelWaiting").activeFocus);
        keyClick(Qt.Key_Return);
        tryVerify(() => offered("whenFinished"));
        verify(!offered("cancelWaiting"));
        verify(shownTexts(screen).includes("SaferUpdate: Installing updates"));

        platform.shutdownHolders = [];
        compare(halt.count, 0);
        verify(!offered("whenFinished"));
        verify(!shownTexts(screen).includes("SaferUpdate: Installing updates"));
        // The keyboard goes back to the preselected action, not lost with the notice.
        verify(action("lock").activeFocus);
    }

    // Shut Down from the launcher while held off: no countdown into
    // logind's refusal, and the offer ready for Enter.
    function test_launcherActionHeldOff(data) {
        harness.writeSettings("[General]\nCountdown=1\n");
        harness.setGreeter(fromShutDown, true);
        harness.setGreeterValue("softwareUpdatePending", false);
        open(data.layout, { shutdownHolders: [saferUpdate] });
        const controls = fastCountdown();
        const halt = signalSpy("haltRequested");
        verify(!controls.countingDown);
        tryVerify(() => action("whenFinished").activeFocus);
        wait(100);
        compare(halt.count, 0);

        // Free again before anyone chose, the countdown goes on.
        platform.shutdownHolders = [];
        verify(controls.countingDown);
        tryCompare(halt, "count", 1);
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
        const controls = fastCountdown();
        const logout = signalSpy("logoutRequested");
        compare(controls.remaining, 3);
        tryCompare(controls, "remaining", 1);
        compare(logout.count, 0);
        tryCompare(logout, "count", 1);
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
