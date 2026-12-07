/***************************************************************************
 *   Copyright (C) 2021 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-07: oznaka prilagojene različice.
 ***( see copyright.txt file at root folder )*******************************/

#include "about.h"

AboutDialog::AboutDialog( QWidget* parent )
           : QDialog( parent )
{
    setupUi(this);

    version->setText( QString( APP_VERSION )+" at Rev "+QString( REVNO )
                     +"\nAmperix: prilagojena različica, github.com/Rokachello/amperix-simulide" );
    compiled->setText( QString( BUILDDATE )+" (dd-MM-yy)" );
    icon->setPixmap( QPixmap(":/simulide.png") );
}
