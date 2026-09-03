// Design tokens — the single source of truth for the UI.
// A pragma Singleton so every component references one shared instance.
// Light/dark aware: every color binds off `dark`, so toggling
// AppState.darkTheme flips the whole UI. Mirrors the original Tailwind
// neutral palette.

pragma Singleton
import QtQuick

QtObject {
    id: root

    property bool dark: AppState.darkTheme

    // Backgrounds
    property color background: dark ? "#0f1117" : "#ffffff"
    property color surface: dark ? "#1a1d27" : "#f9fafb"
    property color surfaceHover: dark ? "#252833" : "#f3f4f6"
    property color sidebar: dark ? "#15171f" : "#f3f4f6"

    // Text
    property color foreground: dark ? "#e5e7eb" : "#111827"
    property color foregroundMuted: dark ? "#9ca3af" : "#4b5563"
    property color foregroundFaint: dark ? "#6b7280" : "#9ca3af"

    // Accent
    property color accent: dark ? "#3b82f6" : "#2563eb"
    property color accentHover: dark ? "#60a5fa" : "#1d4ed8"
    property color accentForeground: "#ffffff"

    // Borders
    property color border: dark ? "#2d3140" : "#e5e7eb"
    property color borderStrong: dark ? "#4b5563" : "#d1d5db"

    // Semantic
    property color error: dark ? "#ef4444" : "#dc2626"
    property color success: dark ? "#22c55e" : "#16a34a"
    property color warning: dark ? "#f59e0b" : "#d97706"

    // Code
    property color codeBackground: dark ? "#0d1117" : "#1e293b"

    // Layout constants (was AppProps)
    property int borderRadius: 8
    property int spacing: 16
    property int sidebarWidth: 260
}
