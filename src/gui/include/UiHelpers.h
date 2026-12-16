#ifndef UI_HELPERS_H
#define UI_HELPERS_H

#include "../../model/triage.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QScrollBar>
#include <QString>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QWidget>

namespace UiHelpers
{

inline QString triagePriorityName(TriagePriority priority)
{
    switch (priority)
    {
    case RESUSCITATION: return "Resuscitation";
    case EMERGENT:      return "Emergent";
    case URGENT:        return "Urgent";
    case LESS_URGENT:   return "Less Urgent";
    case NON_URGENT:    return "Non-Urgent";
    default:            return "Unknown";
    }
}

inline QString triagePriorityColor(TriagePriority priority)
{
    switch (priority)
    {
    case RESUSCITATION: return "#B91C1C"; // Darker foreground for readable badges and table text
    case EMERGENT:      return "#9A3412";
    case URGENT:        return "#92400E";
    case LESS_URGENT:   return "#166534";
    case NON_URGENT:    return "#1D4ED8";
    default:            return "#64748B";
    }
}

inline QString triagePriorityBadgeBg(TriagePriority priority)
{
    switch (priority)
    {
    case RESUSCITATION: return "#FEE2E2";
    case EMERGENT:      return "#FFEDD5";
    case URGENT:        return "#FEF3C7";
    case LESS_URGENT:   return "#DCFCE7";
    case NON_URGENT:    return "#DBEAFE";
    default:            return "#F1F5F9";
    }
}

inline QString buttonStyle(
    const QString &bg,
    const QString &hoverBg,
    const QString &pressedBg = QString(),
    int radius = 8,
    const QString &padding = "0 18px")
{
    const QString activeBg = pressedBg.isEmpty() ? hoverBg : pressedBg;
    return QString(
        "QPushButton {"
        "background-color: %1;"
        "color: #FFFFFF;"
        "border: none;"
        "border-radius: %2px;"
        "padding: %3;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: %4; }"
        "QPushButton:pressed { background-color: %5; }"
        "QPushButton:disabled { background-color: #E2E8F0; color: #334155; border: 1px solid #CBD5E1; }"
    ).arg(bg).arg(radius).arg(padding, hoverBg, activeBg);
}

inline QString tableStyle(int radius = 8, bool showBorder = true)
{
    const QString borderRule = showBorder
        ? "border: 1px solid #E2E8F0;"
        : "border: none;";

    return QString(
        "QTableWidget {"
        "background-color: #FFFFFF;"
        "%1"
        "border-radius: %2px;"
        "gridline-color: #E2E8F0;"
        "color: #1E293B;"
        "selection-background-color: #DBEAFE;"
        "selection-color: #1E3A8A;"
        "}"
        "QTableWidget::item { color: #1E293B; padding: 5px; }"
        "QTableWidget::item:selected { background-color: #DBEAFE; color: #1E3A8A; }"
        "QHeaderView::section {"
        "background-color: #F8FAFC;"
        "color: #475569;"
        "font-weight: bold;"
        "padding: 8px;"
        "border: none;"
        "border-bottom: 1px solid #E2E8F0;"
        "}"
    ).arg(borderRule).arg(radius);
}

inline void configureSmoothTable(QTableWidget *table, bool enableSelection = false)
{
    if (!table)
        return;

    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->setSelectionMode(enableSelection ? QAbstractItemView::SingleSelection : QAbstractItemView::NoSelection);
    if (enableSelection)
        table->setSelectionBehavior(QAbstractItemView::SelectRows);

    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    if (table->verticalScrollBar())
        table->verticalScrollBar()->setSingleStep(20);
    if (table->horizontalScrollBar())
        table->horizontalScrollBar()->setSingleStep(20);
}

inline void highlightTableRow(QTableWidget *table, int row, bool selected, int firstCol, int lastCol)
{
    if (!table || row < 0 || row >= table->rowCount())
        return;

    const QColor bg = selected ? QColor("#EFF6FF") : QColor(row % 2 == 0 ? "#FFFFFF" : "#F8FAFC");
    for (int c = firstCol; c <= lastCol; ++c)
    {
        QTableWidgetItem *item = table->item(row, c);
        if (item)
            item->setBackground(bg);
    }
}

inline void adjustTableColumns(
    QTableWidget *table,
    const int *minWidths,
    int columnCount,
    int fixedRightColumns = 0)
{
    if (!table || !minWidths || columnCount <= 1 || table->columnCount() < columnCount)
        return;

    int totalMin = 0;
    for (int i = 0; i < columnCount; ++i)
        totalMin += minWidths[i];

    int availWidth = table->viewport()->width();
    if (availWidth <= 0)
        availWidth = table->width();

    QHeaderView *header = table->horizontalHeader();
    if (availWidth >= totalMin)
    {
        // Keep column 0 (checkbox) and optional trailing action column fixed.
        header->setSectionResizeMode(0, QHeaderView::Fixed);
        table->setColumnWidth(0, minWidths[0]);

        int fixedWidthSum = minWidths[0];
        const int flexEnd = columnCount - fixedRightColumns;
        for (int i = flexEnd; i < columnCount; ++i)
        {
            header->setSectionResizeMode(i, QHeaderView::Fixed);
            table->setColumnWidth(i, minWidths[i]);
            fixedWidthSum += minWidths[i];
        }

        const int remaining = availWidth - fixedWidthSum;
        const int sumMinFlex = totalMin - fixedWidthSum;
        int allocated = 0;

        for (int i = 1; i < flexEnd - 1; ++i)
        {
            header->setSectionResizeMode(i, QHeaderView::Fixed);
            const int w = (sumMinFlex > 0) ? (minWidths[i] * remaining) / sumMinFlex : minWidths[i];
            table->setColumnWidth(i, w);
            allocated += w;
        }

        header->setSectionResizeMode(flexEnd - 1, QHeaderView::Fixed);
        table->setColumnWidth(flexEnd - 1, remaining - allocated);
    }
    else
    {
        for (int i = 0; i < columnCount; ++i)
        {
            header->setSectionResizeMode(i, QHeaderView::Fixed);
            table->setColumnWidth(i, minWidths[i]);
        }
    }
}

} 

#endif 
