/***************************************************************************
 *   Amperix (github.com/Rokachello/amperix-simulide), 2026-12-15          *
 *   Nova datoteka v spremenjeni različici SimulIDE 1.1.0, GNU GPL v3.     *
 ***( see copyright.txt file at root folder )*******************************/

#ifndef AMPERIXMEAS_H
#define AMPERIXMEAS_H

#include <QString>
#include <QSet>

class Component;

// Blok meritev amperix-sim1-meas/1 (opis: docs/simulide-format.md v repozitoriju Amperix).
// Zapiše se pred </circuit>. Nobena vrstica se ne začne z <item, zato ga originalni
// SimulIDE 1.1 ob odprtju preskoči.
namespace AmperixMeas
{
    // Blok za shranjevanje. circuit: besedilo vezja (circuitToString), za primerjavo s posnetkom.
    // Če simulacija teče: trenutne vrednosti. Če je ustavljena in se vezje od ustavitve električno
    // ni spremenilo: vrednosti zadnjega zagona z atributom lastrun="true". Sicer ničle.
    QString block( QSet<Component*>* compList, const QString& circuit );

    // Posnetek meritev tik pred ustavitvijo simulacije (kliče Simulator::stopSim).
    void snapshot( QSet<Component*>* compList, const QString& circuit );

    // Vezje brez mase: − prvega vira je referenca 0 V (kliče Simulator::startSim).
    void stampReference( QSet<Component*>* compList );

    // Zavrže posnetek (vezje se ravno spreminja, npr. študent zaključuje žico med simulacijo).
    void dropSnapshot();
}

#endif
