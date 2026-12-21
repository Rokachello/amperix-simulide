/***************************************************************************
 *   Amperix (github.com/Rokachello/amperix-simulide), 2026-12-21          *
 *   Nova datoteka v spremenjeni različici SimulIDE 1.1.0, GNU GPL v3.     *
 ***( see copyright.txt file at root folder )*******************************/

#ifndef AMPERIXWARN_H
#define AMPERIXWARN_H

#include <QString>

// Opozorila za pogoste napake pri sestavljanju vezja (v slovenščini): kratek stik vira,
// preobremenjena ali obrnjena LED, nepovezani priključki, ampermeter vezan vzporedno.
// Preverjanje teče med simulacijo (Simulator::timerEvent, ~2x na sekundo); opozorila se
// pokažejo v okvirju čez vezje, ki ne ujame klikov miške in ni v sliki ob shranjevanju.
namespace AmperixWarn
{
    void tick();                   // kliče Simulator::timerEvent po vsakem koraku zaslona
    void clear();                  // simulacija ustavljena: skrij opozorila
    void suspend( bool hide );     // začasno skrij okvir (npr. za sliko vezja)
}

#endif
