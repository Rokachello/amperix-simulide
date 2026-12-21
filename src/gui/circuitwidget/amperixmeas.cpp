/***************************************************************************
 *   Amperix (github.com/Rokachello/amperix-simulide), 2026-12-15          *
 *   Nova datoteka v spremenjeni različici SimulIDE 1.1.0, GNU GPL v3.     *
 *   Zapis meritev v .sim1: blok amperix-sim1-meas/1.                      *
 *   2026-12-20: napetosti vozlišč v vezju brez mase glede na minus vira.   *
 *   2026-12-21: povezan izhod merilnika pomeni, da vezje ima referenco;     *
 *   vezje brez mase dobi referenco 0 V že v simulatorju (stampReference).   *
 ***( see copyright.txt file at root folder )*******************************/

#include <QDateTime>
#include <QHash>
#include <QRegularExpression>
#include <QList>
#include <algorithm>
#include <cmath>

#include "amperixmeas.h"
#include "component.h"
#include "pin.h"
#include "e-node.h"
#include "simulator.h"
#include "meter.h"
#include "probe.h"
#include "freqmeter.h"
#include "ledbase.h"
#include "mcu.h"
#include "subcircuit.h"

#define AMPERIX_MEAS_FORMAT "amperix-sim1-meas/1"
#define AMPERIX_SERIAL_MAX  500   // znakov serijskega izpisa (razčlenjevalnik vzame največ 600)
#define AMPERIX_LED_ON      0.1   // svetlost (0..1), od katere LED na zaslonu vidno sveti

namespace
{
// Vrednost atributa: brez narekovajev in brez prelomov vrstic. Amperix bere datoteko po vrsticah
// in deli po narekovajih, SimulIDE pa išče vrstice, ki se začnejo z <item; zato morata biti
// < in prelom vrstice v besedilu (npr. serijski izpis) vedno ubežana.
QString esc( const QString& s )
{
    QString out;
    out.reserve( s.size() );
    for( QChar c : s )
    {
        ushort u = c.unicode();
        if     ( c == '&'  ) out += "&amp;";
        else if( c == '<'  ) out += "&lt;";
        else if( c == '>'  ) out += "&gt;";
        else if( c == '"'  ) out += "&quot;";
        else if( c == '\'' ) out += "&apos;";
        else if( c == '\n' ) out += "&#10;";
        else if( c == '\t' ) out += "&#9;";
        else if( u < 0x20 || u == 0x7F ) continue;           // \r in drugi krmilni znaki
        else if( u == 0x85 || u == 0x2028 || u == 0x2029 )   // Python jih šteje za prelom vrstice
            out += "&#"+QString::number( u )+";";
        else out += c;
    }
    return out;
}

QString num( double v )
{
    if( !std::isfinite( v ) ) return "nan";
    if( std::fabs( v ) < 1e-12 ) v = 0;  // brez -0 in šuma
    return QString::number( v, 'g', 6 ); // vedno s piko, ne glede na jezik sistema
}

QString serialText( Component* comp )
{
    QString text;
    if( Mcu* mcu = dynamic_cast<Mcu*>( comp ) ) text = mcu->serialOutText();
    else if( SubCircuit* subc = dynamic_cast<SubCircuit*>( comp ) ) // plošča Arduino
    {
        if( Mcu* mcu = dynamic_cast<Mcu*>( subc->getMainComp() ) ) text = mcu->serialOutText();
    }
    text.remove('\r');
    while( text.endsWith('\n') ) text.chop( 1 );
    if( text.size() <= AMPERIX_SERIAL_MAX ) return text;

    text = text.right( AMPERIX_SERIAL_MAX );   // zadnji izpis
    int nl = text.indexOf('\n');               // začni s celo vrstico
    if( nl >= 0 && nl < text.size()-1 ) text = text.mid( nl+1 );
    return "… "+text;
}

bool isJoint( Component* comp )
{
    QString t = comp->itemType();
    return t == "Node" || t == "Tunnel" || t == "Ground" || t == "Bus";
}

// Vezje brez mase (npr. vir, upor in LED v zanki): napetosti so v simulatorju poljubne, smiselne
// so le razlike. Če so vsi elementi »plavajoči«, vrne prvo baterijo/vir (po uid), katere − (rPin)
// je referenca 0 V; sicer nullptr (masa je že določena). comps mora biti urejen po uid.
Component* floatingSource( const QList<Component*>& comps )
{
    static const QSet<QString> floating = {
        "Battery", "Resistor", "Potentiometer", "VarResistor", "Capacitor", "elCapacitor",
        "Inductor", "LDR", "Thermistor", "Diode", "Zener", "Led", "Lamp", "Push", "Switch",
        "Voltimeter", "Amperimeter", "Probe", "Node", "Tunnel", "VoltReg" };
    Component* src = nullptr;
    for( Component* comp : comps )
    {
        if( !floating.contains( comp->itemType() ) ) return nullptr;
        Meter* meter = dynamic_cast<Meter*>( comp );   // izhod meritve je vir proti masi
        if( meter && meter->outPinUsed() )            return nullptr;
        if( !src && comp->itemType() == "Battery" ) src = comp;
    }
    if( src && src->getPins().size() > 1 && src->getPins()[1]->getEnode() ) return src;
    return nullptr;
}

// Vrstice meritev (brez glave). running=true: beri trenutne vrednosti iz simulacije.
QString lines( QSet<Component*>* compList, bool running )
{
    QList<Component*> comps = compList->values();
    std::sort( comps.begin(), comps.end(), []( Component* a, Component* b )
                                          { return a->getUid() < b->getUid(); } );

    QString meters, leds, nodes, serial;
    QHash<eNode*, QString> nodePin;   // eno vozlišče, en pin
    QList<eNode*> nodeOrder;

    // Vsak Ground je v simulatorju svoje vozlišče; masa naj bo zapisana samo enkrat.
    QSet<eNode*> gndNodes;
    bool gndDone = false;
    if( running )
        for( Component* comp : comps )
            if( comp->itemType() == "Ground" )
                for( Pin* pin : comp->getPins() )
                    if( pin && pin->getEnode() ) gndNodes.insert( pin->getEnode() );

    for( Component* comp : comps )
    {
        QString id = esc( comp->getUid() );
        QString kind = esc( comp->itemType() );

        if( Meter* m = dynamic_cast<Meter*>( comp ) )            // Voltimeter, Amperimeter
        {
            double v = running ? m->dispValue() : 0;
            meters += "<meter comp=\""+id+"\" kind=\""+kind+"\" value=\""+num( v )
                    + "\" unit=\""+esc( m->unit() )+"\" />\n";
        }
        else if( Probe* p = dynamic_cast<Probe*>( comp ) )
        {
            double v = running ? p->voltIn() : 0;
            meters += "<meter comp=\""+id+"\" kind=\""+kind+"\" value=\""+num( v )+"\" unit=\"V\" />\n";
        }
        else if( FreqMeter* f = dynamic_cast<FreqMeter*>( comp ) )
        {
            double v = running ? f->freq() : 0;
            meters += "<meter comp=\""+id+"\" kind=\""+kind+"\" value=\""+num( v )+"\" unit=\"Hz\" />\n";
        }
        else if( LedBase* led = dynamic_cast<LedBase*>( comp ) )
        {
            bool   on  = running && led->brightness() >= AMPERIX_LED_ON;
            double cur = running ? led->overCurrent()*led->maxCurrent() : 0;
            leds += "<led comp=\""+id+"\" on=\""+QString( on ? "true" : "false" )
                  + "\" current=\""+num( cur )+"\" />\n";
        }
        QString text = serialText( comp );
        if( !text.isEmpty() )
            serial += "<serial comp=\""+id+"\" text=\""+esc( text )+"\" />\n";

        // Napetosti vozlišč: vozlišča obstajajo samo med simulacijo (po ustavitvi so lahko zastarela).
        if( !running || isJoint( comp ) ) continue;
        for( Pin* pin : comp->getPins() )
        {
            if( !pin || !pin->connector() ) continue;  // samo priključki z žico
            eNode* enode = pin->getEnode();
            if( !enode || nodePin.contains( enode ) ) continue;
            if( gndNodes.contains( enode ) )
            {
                if( gndDone ) continue;
                gndDone = true;
            }
            nodePin[enode] = pin->pinId();
            nodeOrder.append( enode );
        }
    }
    // Ko simulator referenco že vzpostavi (stampReference), je ref ~0; ostane za varnost.
    double ref = 0;
    if( running )
        if( Component* src = floatingSource( comps ) )
            ref = src->getPins()[1]->getEnode()->getVolt();   // rPin = negativni pol
    for( eNode* enode : nodeOrder )
        nodes += "<node pin=\""+esc( nodePin[enode] )+"\" volt=\""+num( enode->getVolt()-ref )+"\" />\n";

    return meters + leds + nodes + serial;
}

// Posnetek ob ustavitvi simulacije (gl. AmperixMeas::snapshot).
bool    s_snap = false;
QString s_snapLines, s_snapTime, s_snapPrint;

// Električni odtis vezja: brez glave in brez atributov, ki opisujejo samo postavitev.
QString fingerprint( const QString& circuit )
{
    static const QRegularExpression layout(
        " (Pos|rotation|hflip|vflip|label|idLabPos|labelrot|valLabPos|valLabRot|pointList|"
        "boardPos|circPos|boardRot|circRot|Show_id|Show_Val|ShowProp)=\"[^\"]*\"" );
    QString c = circuit;
    int start = c.indexOf('\n');
    if( start > 0 ) c = c.mid( start );     // glava <circuit …> ima nastavitve, ne vezja
    c.remove( layout );
    return c;
}

QString simTimeStr()
{
    return num( (double)Simulator::self()->circTime()*1e-12 )+" s";
}

QString header( bool running, bool lastRun, const QString& simtime )
{
    return "<amperix format=\"" AMPERIX_MEAS_FORMAT "\" saved=\""
          + QDateTime::currentDateTime().toString("yyyy-MM-ddTHH:mm:ss")
          + "\" simulating=\""+QString( running ? "true" : "false" )
          + ( lastRun ? "\" lastrun=\"true" : "" )
          + "\" simtime=\""+esc( simtime )+"\">\n";
}
}

void AmperixMeas::snapshot( QSet<Component*>* compList, const QString& circuit )
{
    s_snapLines = lines( compList, true );
    s_snapTime  = simTimeStr();
    s_snapPrint = fingerprint( circuit );
    s_snap = true;
}

void AmperixMeas::dropSnapshot()
{
    s_snap = false;
    s_snapLines.clear();
    s_snapPrint.clear();
}

QString AmperixMeas::block( QSet<Component*>* compList, const QString& circuit )
{
    QString out;
    if( Simulator::self()->isRunning() )   // tudi med premorom
        out = header( true, false, simTimeStr() )+lines( compList, true );
    else if( s_snap && fingerprint( circuit ) == s_snapPrint ) // ustavljeno, vezje nespremenjeno
        out = header( false, true, s_snapTime )+s_snapLines;
    else
        out = header( false, false, simTimeStr() )+lines( compList, false );

    return out+"</amperix>\n";
}

// Referenca 0 V v vezju brez mase: − prvega vira poveže z maso prek majhne prevodnosti, tako da
// sonde in napetosti vozlišč kažejo napetosti glede na minus vira (ne poljubnih, nihajočih vrednosti).
// Kliče Simulator::startSim po stamp() vseh elementov.
void AmperixMeas::stampReference( QSet<Component*>* compList )
{
    static eNode gnd( "" );                // brez id: ni na seznamu, številka 0 = masa
    static ePin* refPin = new ePin( "amperix-ref", 0 );

    refPin->setEnode( nullptr );
    QList<Component*> comps = compList->values();
    std::sort( comps.begin(), comps.end(), []( Component* a, Component* b )
                                          { return a->getUid() < b->getUid(); } );
    Component* src = floatingSource( comps );
    if( !src ) return;

    refPin->setEnode( src->getPins()[1]->getEnode() );
    refPin->setEnodeComp( &gnd );
    refPin->createCurrent();
    refPin->stampAdmitance( 1e-3 );        // 1 mS: tok skozi njo je ~0, ker je vezje zanka
    refPin->stampCurrent( 0 );
}
