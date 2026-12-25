#pragma once

#include <QString>
#include <array>
#include <QColor>

namespace Theme {
inline const QColor Navy("#1E293B");
inline const QColor Blue("#2563EB");
inline const QColor Teal("#0891B2");
inline const QColor Purple("#7C3AED");
inline const QColor Orange("#F97316");
inline const QColor Red("#DC2626");
inline const QColor Green("#16A34A");
inline const QColor Amber("#F59E0B");
inline const QColor Slate("#64748B");
inline const QColor Light("#EEF2F7");
inline const QColor Border("#DFE6EF");

inline const std::array<QColor, 6> ProcessColors{
    QColor("#38BDF8"), QColor("#A78BFA"), QColor("#34D399"),
    QColor("#FB7185"), QColor("#FBBF24"), QColor("#60A5FA")
};

inline QColor processColor(int pid) {
    return ProcessColors[pid < 0 ? 0 : (pid % static_cast<int>(ProcessColors.size()))];
}

inline const QString StyleSheet = R"(
    QMainWindow { background:#0b1220; }
    QWidget { font-family:"Segoe UI"; color:#dbe7f5; }
    QTabWidget::pane { border:0; background:#0b1220; }
    QTabBar::tab { background:#172338; color:#a8b7cc; padding:11px 24px;
                   border-top-left-radius:9px; border-top-right-radius:9px; }
    QTabBar::tab:selected { background:#172338; color:#f1f5f9; font-weight:700;
                             border-bottom:3px solid #38bdf8; }
    QGroupBox { background:#111c2f; border:1px solid #2b3b54; border-radius:12px;
                margin-top:14px; padding:14px 12px 12px;
                font-weight:700; color:#e2e8f0; }
    QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 8px; }
    QPushButton { background:#2563eb; color:#ffffff; border:0; border-radius:7px;
                  padding:9px 14px; font-weight:700; min-height:20px; }
    QPushButton:hover { background:#1d4ed8; }
    QPushButton:pressed { background:#1e40af; }
    QPushButton:disabled { background:#475569; color:#cbd5e1; }
    QLineEdit, QSpinBox, QComboBox { background:#172338; border:1px solid #3b4c66;
                                     border-radius:6px; padding:7px 8px;
                                     min-height:18px; color:#e2e8f0; }
    QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border:2px solid #38bdf8;
                                                       background:#1b2a42; }
    QComboBox QAbstractItemView { background:#172338; color:#e2e8f0;
                                  selection-background-color:#1d4ed8; }
    QListWidget, QPlainTextEdit { background:#172338; color:#dbe7f5;
                                  border:1px solid #2b3b54; border-radius:7px; }
    QTableWidget { background:#111c2f; alternate-background-color:#172338;
                   color:#e2e8f0; gridline-color:#2b3b54;
                   border:1px solid #2b3b54; border-radius:7px;
                   selection-background-color:#1e3a5f; selection-color:#f1f5f9; }
    QTableWidget::item { color:#e2e8f0; padding:6px; }
    QTableWidget::item:selected { background:#1e3a5f; color:#f1f5f9; }
    QHeaderView::section { background:#1e293b; color:#f1f5f9; padding:8px 6px;
                           border:0; border-right:1px solid #334155;
                           font-weight:700; }
    QScrollArea { border:0; background:#0b1220; }
    QScrollBar:vertical { background:#111c2f; width:12px; margin:2px; }
    QScrollBar::handle:vertical { background:#475569; min-height:28px; border-radius:5px; }
    QScrollBar::handle:vertical:hover { background:#64748b; }
    QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    QScrollBar:horizontal { background:#111c2f; height:12px; margin:2px; }
    QScrollBar::handle:horizontal { background:#475569; min-width:28px; border-radius:5px; }
    QScrollBar::handle:horizontal:hover { background:#64748b; }
    QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width:0; }
    QSlider::groove:horizontal { height:5px; background:#334155; border-radius:2px; }
    QSlider::handle:horizontal { width:14px; margin:-5px 0; border-radius:7px;
                                 background:#38bdf8; }
    QLabel { color:#cbd5e1; }
)";
}
