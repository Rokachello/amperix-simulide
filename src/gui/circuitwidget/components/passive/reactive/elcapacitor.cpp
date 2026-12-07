/***************************************************************************
 *   Copyright (C) 2018 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-07: evropski simbol (IEC 60617) z znakom +.
 ***( see copyright.txt file at root folder )*******************************/

#include <QPainter>

#include "elcapacitor.h"
#include "itemlibrary.h"
#include "simulator.h"
#include "e-pin.h"

#define tr(str) simulideTr("elCapacitor",str)

Component* elCapacitor::construct( QString type, QString id )
{ return new elCapacitor( type, id ); }

LibraryItem* elCapacitor::libraryItem()
{
    return new LibraryItem(
        tr("Electrolytic Capacitor"),
        "Reactive",
        "elcapacitor.png",
        "elCapacitor",
        elCapacitor::construct);
}

elCapacitor::elCapacitor( QString type, QString id )
           : CapacitorBase( type, id )
{
    Simulator::self()->addToUpdateList( this );
}
elCapacitor::~elCapacitor(){}

void elCapacitor::updateStep()
{
    double volt = m_ePin[0]->getVoltage() - m_ePin[1]->getVoltage();
    bool crashed = ( volt < -1e-6 );
    if( crashed || (crashed != m_crashed) )
    {
        m_crashed = crashed;
        update();
}   }

void elCapacitor::paint( QPainter* p, const QStyleOptionGraphicsItem* option, QWidget* widget )
{
    Component::paint( p, option, widget );

    // Amperix: simbol po IEC 60617 (evropski): pozitivna plošča prazna, negativna polna, znak +.
    // Pozitivni priključek je lPin (levo): updateStep() javi okvaro, ko je V(lPin)-V(rPin) < 0.
    QPen pen = p->pen();
    pen.setWidthF( 1.5 );
    p->setPen( pen );

    p->setBrush( Qt::NoBrush );
    p->drawRect( QRectF(-4,-7, 2.5, 14 ) );              // plošča +

    p->setBrush( pen.color() );
    p->drawRect( QRectF( 1.5,-7, 2.5, 14 ) );            // plošča -

    p->drawLine( QPointF(-9.5,-5 ), QPointF(-5.5,-5 ) ); // znak +
    p->drawLine( QPointF(-7.5,-7 ), QPointF(-7.5,-3 ) );

    Component::paintSelected( p );
}
