/**
 * @file statistics_ui.h
 * @brief Sales statistics terminal entry point.
 */
#ifndef SOE_STATISTICS_UI_H
#define SOE_STATISTICS_UI_H

#include "model.h"

/* Ask for the date range, then print the summary from the statistics library. */
void StatisticsUi_ShowSales(const Database *db);

#endif
