//---------------------------------------------------------------------------
// Filename: Logging.h
// Author: Charles Bassani
// Description: Custom Qt message handler
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QLoggingCategory>

//---------------------------------------------------------------------------
// Qt Macros
//---------------------------------------------------------------------------
Q_DECLARE_LOGGING_CATEGORY(CORE)
Q_DECLARE_LOGGING_CATEGORY(SQL)
Q_DECLARE_LOGGING_CATEGORY(NETWORK)
Q_DECLARE_LOGGING_CATEGORY(FS)
Q_DECLARE_LOGGING_CATEGORY(SERVER)
Q_DECLARE_LOGGING_CATEGORY(THEME)
Q_DECLARE_LOGGING_CATEGORY(DB)
Q_DECLARE_LOGGING_CATEGORY(TEST)

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void customMessagePattern(QtMsgType arg_type,
                          const QMessageLogContext& arg_ctx,
                          const QString& arg_msg);