//---------------------------------------------------------------------------
// Filename: ModCategoryLoader.h
// Author: Charles Bassani
// Description: Loads the categories the mod browser can filter by, once per
//              source and project type
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>

#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModCategoryLoader : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModCategoryLoader(QObject* argp_parent = nullptr);
    ~ModCategoryLoader() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Does nothing when these categories are already loaded or on their way
    void fetch(const QString& arg_source, const QString& arg_projectType, int arg_curseForgeClassId);
    void reset();
    QString displayName(const QString& arg_name) const;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QVariantList categories() const;
    bool loading() const;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<NetworkTicket> mp_ticket;
    QVariantList m_categories;
    QString m_key;              //Source and project type loaded, empty for none
    bool m_loading = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void changed();
    void errorOccurred(const QString& arg_message);
};
