/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-20: dvopolni napetostni vir (DC).
 ***( see copyright.txt file at root folder )*******************************/

#ifndef BATTERY_H
#define BATTERY_H

#include "comp2pin.h"
#include "e-resistor.h"

class LibraryItem;

class Battery : public Comp2Pin, public eResistor
{
    public:
        Battery( QString type, QString id );
        ~Battery();

 static Component* construct( QString type, QString id );
 static LibraryItem* libraryItem();

 // Amperix: dvopolni napetostni vir; v datoteki je Battery z DcSource="true"
 static Component* constructDc( QString type, QString id );
 static LibraryItem* libraryItemDc();

        bool dcSource() { return m_dcSource; }
        void setDcSource( bool dc );

        double volt() { return m_volt; }
        void setVolt( double volt );

        virtual void setRes( double resist ) override;

        virtual void stamp() override;
        virtual void updateStep() override;

        virtual void paint( QPainter* p, const QStyleOptionGraphicsItem* option, QWidget* widget ) override;

    private:
        double m_volt;

        bool m_connected;
        bool m_dcSource;
};

#endif
