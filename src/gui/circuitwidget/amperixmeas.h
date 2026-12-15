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
    QString block( QSet<Component*>* compList );
}

#endif
