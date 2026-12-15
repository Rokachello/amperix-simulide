/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-15: simbol LED po IEC 60617 (puščici), sij sorazmeren svetlosti.
 ***( see copyright.txt file at root folder )*******************************/

#include <QPainter>
#include <QRadialGradient>
#include <QtMath>
#include <QMenu>

#include "led.h"
#include "pin.h"
#include "itemlibrary.h"

#include "stringprop.h"

#define tr(str) simulideTr("Led",str)

Component* Led::construct( QString type, QString id )
{ return new Led( type, id ); }

LibraryItem* Led::libraryItem()
{
    return new LibraryItem(
        tr("Led"),
        "Leds",
        "led.png",
        "Led",
        Led::construct);
}

Led::Led( QString type, QString id )
   : LedBase( type, id )
{
    m_area = QRect(-14,-19, 28, 33 ); // Amperix: prostor za puščici in sij

    m_linker = true;

    m_pin.resize( 2 );
    m_pin[0] = new Pin( 180, QPoint(-16, 0 ), m_id+"-lPin", 0, this);
    m_pin[1] = new Pin(   0, QPoint( 16, 0 ), m_id+"-rPin", 1, this);
    m_pin[0]->setLength( 8 );

    setEpin( 0, m_pin[0] );
    setEpin( 1, m_pin[1] );

    addPropGroup( { "Hidden", {
new StrProp<Led>("Links", "Links","", this, &Led::getLinks , &Led::setLinks )
    }, groupHidden} );
}
Led::~Led(){}

void Led::voltChanged()
{
    eLed::voltChanged();
    if( !m_converged ) return;

    for( Component* comp : m_linkedComp ) comp->setLinkedValue( m_current );
}

void Led::contextMenuEvent( QGraphicsSceneContextMenuEvent* event )
{
    if( !acceptedMouseButtons() ) { event->ignore(); return; }

    event->accept();
    QMenu* menu = new QMenu();

    if( !parentItem() )
    {
        QAction* linkCompAction = menu->addAction( QIcon(":/subcl.png"),tr("Link to Component") );
        QObject::connect( linkCompAction, &QAction::triggered, [=](){ slotLinkComp(); } );

        menu->addSeparator();
    }
    Component::contextMenu( event, menu );
    menu->deleteLater();
}

void Led::drawBackground( QPainter* p )
{
    p->drawEllipse(-6,-8, 16, 16 );
}

void Led::drawForeground( QPainter* p )
{
    static const QPointF points[3] = {
        QPointF( 8, 0 ),
        QPointF(-3,-6 ),
        QPointF(-3, 6 ) };

    p->drawPolygon( points, 3 );
    p->drawLine( 8,-4, 8, 4 );
    p->drawLine(-6, 0, 10, 0 );
}

// Amperix: simbol po IEC 60617 (kot dioda, z dvema puščicama navzven). Ugasnjena LED je
// standardni črn simbol; prižgana ima trikotnik in puščici v svoji barvi in sij okoli,
// oboje sorazmerno svetlosti. Prevelik tok: rdeč obris, uničena LED: siva.
void Led::paint( QPainter* p, const QStyleOptionGraphicsItem* option, QWidget* widget )
{
    Component::paint( p, option, widget );

    int    inten = m_intensity;
    double b     = qMin( inten, 255 )/255.0;
    QColor full;                                // nasičena barva za prikaz na svetlem ozadju
    switch( m_ledColor ){
        case yellow: full = QColor( 255, 200,   0 ); break;
        case red:    full = QColor( 255,  20,  20 ); break;
        case green:  full = QColor(   0, 210,  40 ); break;
        case blue:   full = QColor(  30,  90, 255 ); break;
        case orange: full = QColor( 255, 120,   0 ); break;
        case purple: full = QColor( 190,  40, 255 ); break;
        default:     full = QColor( 255, 255, 255 ); break;
    }
    bool   lit   = !m_crashed && b > 0.02;

    if( lit )                                   // sij
    {
        QRadialGradient grad( QPointF( 0, 0 ), 15 );
        QColor c0 = full; c0.setAlpha( int( 90+165*b ) );
        QColor c1 = full; c1.setAlpha( 0 );
        grad.setColorAt( 0.0, c0 );
        grad.setColorAt( 1.0, c1 );
        p->setPen( Qt::NoPen );
        p->setBrush( grad );
        p->drawEllipse( QPointF( 0, 0 ), 15, 15 );
    }
    QColor body = Qt::black;                    // trikotnik in puščici
    if( m_crashed ) body = QColor( 130, 130, 130 );
    else if( lit )                              // od črne do polne barve
    {
        double k = qSqrt( b );
        body = QColor( int( full.red()*k ), int( full.green()*k ), int( full.blue()*k ) );
    }

    QColor line = Qt::black;                    // obris in prečka
    if( m_warning ) line = QColor( 230, 0, 0 );

    QPen pen( line, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin );
    p->setPen( pen );
    p->setBrush( body );

    static const QPointF tri[3] = {
        QPointF( 7, 0 ),
        QPointF(-8,-7 ),
        QPointF(-8, 7 ) };
    p->drawPolygon( tri, 3 );

    pen.setWidth( 3 );
    p->setPen( pen );
    p->drawLine( 7,-6, 7, 6 );

    // Puščici (svetloba gre ven)
    QColor arrow = lit ? body : line;
    pen.setColor( arrow );
    pen.setWidthF( 1.2 );
    p->setPen( pen );
    p->setBrush( arrow );
    for( int dx : { -5, 2 } )
    {
        QPointF a( dx, -8 ), e( dx+6, -15 );
        p->drawLine( a, e );
        QPointF head[3] = { e, QPointF( e.x()-3.6, e.y()+0.8 ), QPointF( e.x()-0.6, e.y()+3.6 ) };
        p->drawPolygon( head, 3 );
    }
    Component::paintSelected( p );
}
