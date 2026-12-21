/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-15: getterja za zapis meritev v .sim1;
 *   2026-12-21: izhod meritve (tretji pin) privzeto skrit, vklop v lastnostih.
 ***( see copyright.txt file at root folder )*******************************/

#ifndef METER_H
#define METER_H

#include "e-resistor.h"
#include "component.h"

class IoPin;

class Meter : public Component, public eResistor
{
    public:
        Meter( QString type, QString id );
        ~Meter();

        virtual bool setPropStr( QString prop, QString val ) override;

        bool swithchPins() { return m_switchPins; }
        void setSwitchPins( bool s );

        double  dispValue() { return m_dispValue; } // Amperix: prikazana vrednost
        QString unit()      { return m_unit; }

        // Amperix: izhod meritve (pin outnod, napetostni vir proti masi) je privzeto skrit.
        bool outPin() { return m_showOut; }
        void setOutPin( bool show );
        bool outPinUsed();          // na izhod je priključena žica
        void showOutIfUsed();       // po nalaganju: povezan izhod ostane viden (stare datoteke)

        virtual void initialize() override { m_crashed = false;}
        virtual void updateStep() override;

        virtual void paint( QPainter* p, const QStyleOptionGraphicsItem* option, QWidget* widget ) override;

    protected:
        virtual void setflip() override;

        QString m_unit;
        double m_dispValue;
        bool m_switchPins;
        bool m_showOut;

        IoPin* m_outPin;
        QGraphicsSimpleTextItem m_display;
};

#endif
