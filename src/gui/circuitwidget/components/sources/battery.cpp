/***************************************************************************
 *   Copyright (C) 2020 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-07: oznaka polaritete + in -;
 *   2026-12-20: dvopolni napetostni vir (DC), krog z + in −.
 ***( see copyright.txt file at root folder )*******************************/

#include "battery.h"
#include "simulator.h"
#include "circuitwidget.h"
#include "itemlibrary.h"
#include "pin.h"

#include "doubleprop.h"
#include "boolprop.h"

#include <QtMath>

#define tr(str) simulideTr("Battery",str)

Component* Battery::construct( QString type, QString id )
{ return new Battery( type, id ); }

LibraryItem* Battery::libraryItem()
{
    return new LibraryItem(
        tr("Battery"),
        "Sources",
        "battery.png",
        "Battery",
        Battery::construct );
}

// Amperix: dvopolni napetostni vir. Je baterija (enak model: napetost in notranja upornost),
// z drugim simbolom. V datoteko se zapiše kot itemtype="Battery" z DcSource="true", zato ga
// izvirni SimulIDE odpre kot baterijo (električno enako), Amperix pa ga prepozna kot vir.
Component* Battery::constructDc( QString, QString id )
{
    Battery* b = new Battery( "Battery", id );
    b->setDcSource( true );
    return b;
}

LibraryItem* Battery::libraryItemDc()
{
    return new LibraryItem(
        tr("Voltage Source (DC)"),
        "Sources",
        "dcsource.png",
        "DcSource",
        Battery::constructDc );
}

Battery::Battery( QString type, QString id )
       : Comp2Pin( type, id )
       , eResistor( id )
{
    m_area = QRect( -10, -10, 20, 20 );

    m_volt = 5;
    m_admit = 1e3;
    m_dcSource = false;

    m_ePin[0] = m_pin[0];
    m_ePin[1] = m_pin[1];

    m_pin[0]->setColor( Qt::red );

    setLabelPos(-18,-22, 0 );
    setValLabelPos(-10, 10, 0 ); // x, y, rot

    Simulator::self()->addToUpdateList( this );

    addPropGroup( { tr("Main"), {
new DoubProp<Battery>( "Voltage"   , tr("Voltage")   ,"V", this, &Battery::volt, &Battery::setVolt ),
new DoubProp<Battery>( "Resistance", tr("Resistance"),"Ω", this, &Battery::res,  &Battery::setRes ),
    },0 } );
    addPropGroup( { "Hidden", {
new BoolProp<Battery>( "DcSource", "","", this, &Battery::dcSource, &Battery::setDcSource )
    }, groupHidden } );
}
Battery::~Battery() {}

void Battery::setDcSource( bool dc ) // Amperix
{
    m_dcSource = dc;
    if( dc ){
        m_area = QRect(-12,-12, 24, 24 );
        m_pin[0]->setLength( 6 );
        m_pin[1]->setLength( 6 );
        setLabelPos(-16,-26, 0 );
        setValLabelPos(-14, 12, 0 );
        if( showProp().isEmpty() ) setShowProp("Voltage"); // napetost vidna ob simbolu
    }
    update();
}

void Battery::stamp()
{
    eResistor::stamp();

    m_connected = m_pin[0]->isConnected() && m_pin[1]->isConnected();

    if( m_connected ){
        m_pin[0]->createCurrent();
        m_pin[1]->createCurrent();
        m_pin[0]->stampCurrent( m_volt*m_admit );
        m_pin[1]->stampCurrent(-m_volt*m_admit );
    }
}

void Battery::updateStep()
{
    if( !m_changed ) return;
    m_changed = false;

    if( !m_connected ) return;
    stampAdmit();
    m_pin[0]->stampCurrent( m_volt*m_admit );
    m_pin[1]->stampCurrent(-m_volt*m_admit );
}

void Battery::setVolt( double volt )
{
    if( volt < 1e-12 ) volt = 1e-12;
    m_volt = volt;
    m_changed = true;
}

void Battery::setRes( double resist )
{
    if( resist < 1e-14 ) resist = 1e-14;
    m_admit = 1/resist;
    m_changed = true;
}

void Battery::paint( QPainter* p, const QStyleOptionGraphicsItem* option, QWidget* widget )
{
    Component::paint( p, option, widget );

    if( m_dcSource ) // Amperix: krog z + in − v notranjosti (simbol iz učbenikov)
    {
        QPen pen = p->pen();
        pen.setWidthF( 1.5 );
        p->setPen( pen );
        p->setBrush( Qt::NoBrush );
        p->drawEllipse( QPointF( 0, 0 ), 10, 10 );

        pen.setWidthF( 1.4 );
        p->setPen( pen );
        p->drawLine( QPointF(-7.5, 0 ), QPointF(-2.5, 0 ) );   // + pri lPin (pozitivni pol)
        p->drawLine( QPointF(-5, -2.5 ), QPointF(-5, 2.5 ) );

        // − pri rPin: vedno vodoravno na zaslonu, tudi ko je element zasukan
        double a = qDegreesToRadians( -rotation() );
        QPointF d( 2.5*qCos( a ), 2.5*qSin( a ) );
        p->drawLine( QPointF( 5, 0 )-d, QPointF( 5, 0 )+d );

        Component::paintSelected( p );
        return;
    }
    QPen pen = p->pen();
    pen.setWidth(3);
    p->setPen(pen);

    p->drawLine(-7,-8,-7, 8 );
    p->drawLine(-2,-3,-2, 3 );
    p->drawLine( 3,-8, 3, 8 );
    p->drawLine( 8,-3, 8, 3 );

    // Amperix: oznaka polaritete (+ pri dolgi plošči, - pri kratki)
    pen.setWidthF( 1 );
    p->setPen( pen );
    p->drawLine(-13,-10,-9,-10 );
    p->drawLine(-11,-12,-11,-8 );
    p->drawLine( 6,-10, 10,-10 );

    Component::paintSelected( p );
}
