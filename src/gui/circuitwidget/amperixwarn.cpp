/***************************************************************************
 *   Amperix (github.com/Rokachello/amperix-simulide), 2026-12-21          *
 *   Nova datoteka v spremenjeni različici SimulIDE 1.1.0, GNU GPL v3.     *
 *   Opozorila za pogoste napake pri sestavljanju vezja.                   *
 ***( see copyright.txt file at root folder )*******************************/

#include <QCoreApplication>
#include <QLabel>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <cmath>

#include "amperixwarn.h"
#include "circuit.h"
#include "circuitview.h"
#include "component.h"
#include "pin.h"
#include "e-node.h"
#include "meter.h"
#include "ledbase.h"

namespace {

QPointer<QLabel> s_label;
bool s_hidden = false;      // okvir začasno skrit (slika vezja)
int  s_tick = 0;
QString s_shown;            // trenutno prikazano besedilo
QHash<QString,int> s_reverse; // LED obrnjena: zaporedni pregledi (sproži šele po ~1,5 s)

QString nameOf( Component* c )
{
    QString n = c->idLabel().trimmed();
    return n.isEmpty() ? c->getUid() : n;
}

void show( const QStringList& msgs )
{
    QString text;
    if( !msgs.isEmpty() ) text = "⚠ "+msgs.mid( 0, 4 ).join( "\n⚠ " );
    if( msgs.size() > 4 ) text += "\n"+QCoreApplication::translate( "AmperixWarn", "… and %1 more").arg( msgs.size()-4 );

    if( text.isEmpty() )
    {
        if( s_label ) s_label->hide();
        s_shown.clear();
        return;
    }
    CircuitView* view = CircuitView::self();
    if( !view ) return;
    if( !s_label )
    {
        s_label = new QLabel( view->viewport() );
        s_label->setAttribute( Qt::WA_TransparentForMouseEvents ); // klik gre skozi na vezje
        s_label->setWordWrap( true );
        s_label->setStyleSheet( "QLabel { background-color: rgba(255,200,0,235); color: #3a2a00;"
                                " border: 1px solid #b08000; border-radius: 6px; padding: 6px 10px;"
                                " font-size: 13px; font-weight: bold; }" );
    }
    if( text != s_shown )
    {
        s_label->setText( text );
        s_shown = text;
    }
    int w = qMin( 460, view->viewport()->width()-20 );
    s_label->setFixedWidth( qMax( 100, w ) );
    s_label->adjustSize();
    s_label->move( 10, 10 );
    if( s_hidden ) s_label->hide();
    else           s_label->show();
    s_label->raise();
}

QStringList check()
{
    QStringList msgs;
    static const QSet<QString> twoPin = {
        "Resistor", "Led", "Diode", "Zener", "Capacitor", "elCapacitor", "Inductor", "Battery",
        "Voltimeter", "Amperimeter", "Lamp" };

    QList<Component*> comps = Circuit::self()->compList()->values();
    std::sort( comps.begin(), comps.end(), []( Component* a, Component* b )
                                          { return a->getUid() < b->getUid(); } );
    QSet<QString> seenReverse;
    for( Component* comp : comps )
    {
        QString type = comp->itemType();
        std::vector<Pin*> pins = comp->getPins();
        QString name = nameOf( comp );

        if( type == "Battery" && pins.size() > 1 )                       // kratek stik vira
        {
            eNode* a = pins[0]->getEnode();
            if( a && a == pins[1]->getEnode() )
                msgs << QCoreApplication::translate( "AmperixWarn", "Short circuit: + and − of %1 are connected together.").arg( name );
        }
        if( LedBase* led = dynamic_cast<LedBase*>( comp ) )              // LED
        {
            double oc = led->overCurrent();
            if( oc > 2 )        msgs << QCoreApplication::translate( "AmperixWarn", "LED %1 is destroyed (too much current). Put a resistor in series with the LED.").arg( name );
            else if( oc > 1.5 ) msgs << QCoreApplication::translate( "AmperixWarn", "LED %1: current is too high. Put a resistor in series with the LED.").arg( name );
            else if( pins.size() > 1 && type == "Led" )
            {
                double v = pins[0]->getVoltage()-pins[1]->getVoltage();   // obrnjena: anoda na minusu
                if( v < -1.0 )
                {
                    int n = s_reverse.value( comp->getUid() )+1;
                    s_reverse[comp->getUid()] = n;
                    seenReverse.insert( comp->getUid() );
                    if( n >= 3 ) msgs << QCoreApplication::translate( "AmperixWarn", "LED %1 is reversed: the anode (+) must face the plus of the source.").arg( name );
                }
            }
        }
        if( type == "Amperimeter" )                                       // vzporedno z virom
        {
            Meter* m = dynamic_cast<Meter*>( comp );
            if( m && std::fabs( m->dispValue() ) > 5 )
                msgs << QCoreApplication::translate( "AmperixWarn", "Ammeter %1: current is very high. Connect an ammeter in series, not in parallel with the source.").arg( name );
        }
        if( twoPin.contains( type ) )                                    // nepovezan priključek
        {
            for( int i=0; i<pins.size() && i<2; ++i )
            {
                Pin* p = pins[i];
                if( p->unused() || p->connector() ) continue;
                QString which = p->amperixHint();
                if( which.isEmpty() ) which = QString::number( i+1 );
                msgs << QCoreApplication::translate( "AmperixWarn", "%1: terminal not connected – %2").arg( name ).arg( which );
            }
        }
    }
    for( const QString& id : s_reverse.keys() )                          // ponastavi števce
        if( !seenReverse.contains( id ) ) s_reverse.remove( id );
    msgs.removeDuplicates();
    return msgs;
}

} // namespace

void AmperixWarn::tick()
{
    if( s_tick++ % 10 != 2 ) return;       // prvi pregled ~0,1 s po zagonu, nato ~2x na sekundo (zaslon 20 Hz)
    show( check() );
}

void AmperixWarn::clear()
{
    s_tick = 0;
    s_reverse.clear();
    show( QStringList() );
}

void AmperixWarn::suspend( bool hide )
{
    s_hidden = hide;
    if( s_label ) { if( hide ) s_label->hide(); else if( !s_shown.isEmpty() ) s_label->show(); }
}
