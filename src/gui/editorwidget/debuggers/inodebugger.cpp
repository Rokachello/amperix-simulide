/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   Spremenjeno za Amperix (github.com/Rokachello/amperix-simulide), 2026-12-07: samodejno iskanje Arduino IDE; skica se samodejno kopira v mapo s pravim imenom; pregleden izpis prevajanja.
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QSettings>
#include <QProcessEnvironment>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
//#include <QDebug>

#include "inodebugger.h"
#include "codeeditor.h"
#include "outpaneltext.h"
#include "propdialog.h"
#include "mainwindow.h"
#include "circuit.h"
#include "utils.h"

#include "stringprop.h"

InoDebugger::InoDebugger( CodeEditor* parent, OutPanelText* outPane )
           : AvrGccDebugger( parent, outPane )
{
    m_version = 0;
    m_board = "Uno";
    m_buildPath = MainWindow::self()->getConfigPath("codeeditor/buildIno");

    m_enumUids = QStringList()
        << "Uno"
        << "Mega"
        << "Nano"
        << "Duemilanove"
//        << "Leonardo"
        << "Custom";

    m_enumNames = QStringList()
            << "Uno"
            << "Mega"
            << "Nano"
            << "Duemilanove"
//            << "Leonardo"
            << tr("custom");

    addProperty( tr("Compiler Settings"),
    new StrProp<Compiler>("InclPath", tr("Libraries Path"),"", this
                           , &Compiler::includePath, &Compiler::setIncludePath, 0,"path") );

    addFilePropHead();

    addProperty( "Compiler Settings",
    new StrProp<InoDebugger>( "Board", tr("Board"),"", this
                          , &InoDebugger::getBoard,&InoDebugger::setBoard, 0,"enum") );

    addProperty( "Compiler Settings",
    new StrProp<InoDebugger>( "CustomBoard", tr("Custom Board"),"", this, &InoDebugger::customBoard, &InoDebugger::setCustomBoard, 0 ) );
}
InoDebugger::~InoDebugger() {}

void InoDebugger::setToolPath( QString path )
{
    QString builder = "arduino-builder";
    #ifndef Q_OS_UNIX
    builder += ".exe";
    #endif
    if( QFile::exists( path+builder) )
    {
        m_version = 1;
        m_toolPath = path+"hardware/tools/avr/bin/";

        // Find sketchBook
        QString Scommand = path+"arduino";
        #ifndef Q_OS_UNIX
        Scommand += "_debug.exe";
        #endif
        Scommand = addQuotes( Scommand );
        Scommand += " --get-pref sketchbook.path";

        QProcess getSkBook( this );  // Get sketchBook Path
        getSkBook.start( Scommand );
        getSkBook.waitForFinished();
        m_sketchBook = getSkBook.readAllStandardOutput();
        m_sketchBook = m_sketchBook.remove("\r").remove("\n");
        getSkBook.close();

        m_outPane->appendLine( "Found Arduino Version 1" );
    }
    else{
        builder = "arduino-cli";
        #ifndef Q_OS_UNIX
        builder += ".exe";
        #endif

        builder = findFile( path+"resources/app/", builder );

        if( QFile::exists( builder) )
        {
            m_version = 2;
            QString command = builder;
            command = addQuotes( command );
            command += " config dump";

            QProcess getConfig( this );  // Get config
            getConfig.start( command );
            getConfig.waitForFinished();
            QString config = getConfig.readAllStandardOutput();
            getConfig.close();
            //qDebug() << config;

            QStringList configLines = config.split( "\n" );
            QRegExp rx( "^  data: .*$" );
            int idx = configLines.indexOf(rx);
            if( idx != -1 )
            {
                m_toolPath = QDir::fromNativeSeparators( configLines[idx].mid( 8 ) )+"/packages/arduino/tools/avr-gcc/";
                QDir toolDir( m_toolPath );
                QStringList dirList = toolDir.entryList( QDir::Dirs, QDir::Name | QDir::Reversed );
                if( !dirList.isEmpty() ) m_toolPath += dirList[0]+"/bin/";
            }
            QDir pathDir( path );
            builder = pathDir.relativeFilePath( builder );
            m_outPane->appendLine( "Found Arduino Version 2" );
        }
        else{                                          // Executable not found
            m_outPane->appendText( "\nArduino" );
            toolChainNotFound();
            return;
        }
    }
    m_builder = builder;
    m_arduinoPath = path;
    MainWindow::self()->settings()->setValue( m_compName+"_toolPath", path );
}

bool InoDebugger::upload() // Copy hex file to Circuit folder, then upload
{
    QString circDir  = Circuit::self()->getFilePath();
    if( !circDir.isEmpty() )
    {
        QString firmPath =  m_firmware;

        QDir circuitDir = QFileInfo( circDir ).absoluteDir();
        m_firmware = circuitDir.absolutePath()+"/"+m_fileName+".hex";
        circuitDir.remove( m_fileName+".hex" );
        QFile::copy( firmPath, m_firmware );
    }
    return BaseDebugger::upload();
}

// Amperix: če pot do Arduino IDE ni nastavljena, jo poišči na običajnih mestih, da študentu ni
// treba ničesar nastavljati. Ročno nastavljena pot ima prednost (readSettings jo prebere prej).
void InoDebugger::readSettings()
{
    Compiler::readSettings();
    if( m_version != 0 ) return;

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QStringList candidates;
    candidates << QCoreApplication::applicationDirPath()+"/arduino/"; // priložen v paketu
#ifdef Q_OS_WIN
    candidates << env.value("LOCALAPPDATA")+"/Programs/Arduino IDE/"   // Arduino IDE 2, en uporabnik
               << env.value("ProgramFiles")+"/Arduino IDE/"            // Arduino IDE 2, vsi uporabniki
               << env.value("ProgramFiles")+"/Arduino/"                // Arduino 1.8
               << env.value("ProgramFiles(x86)")+"/Arduino/";
    QString exe = ".exe";
#else
    candidates << QDir::homePath()+"/arduino-ide/" << "/opt/arduino-ide/" << "/usr/share/arduino/";
    QString exe = "";
#endif
    for( QString c : candidates )
    {
        c = QDir::fromNativeSeparators( c );
        if( !QDir( c ).exists() ) continue;
        bool v1 = QFile::exists( c+"arduino-builder"+exe );
        bool v2 = QDir( c+"resources/app/" ).exists()
               && !findFile( c+"resources/app/", "arduino-cli"+exe ).isEmpty();
        if( !v1 && !v2 ) continue;
        setToolPath( c );
        if( m_version != 0 )
        {
            m_outPane->appendLine( "Arduino: najden samodejno v "+c );
            return;
        }
    }
}

int InoDebugger::compile( bool debug )
{
    if( m_version == 0 ) { toolChainNotFound(); return -1; }
    QApplication::setOverrideCursor(Qt::WaitCursor);

    m_fileList.clear();
    m_fileList.append( m_file );
    preProcess();

    QString cBuildPath = m_buildPath+"/build";
    QString cCachePath = m_buildPath+"/cache";

    QDir dir( m_buildPath );
    bool b = dir.cd( "build" );
    if( b ) dir.removeRecursively();   // Remove old files
    dir.mkpath( cBuildPath );  // Create build folder
    dir.mkpath( cCachePath );  // Create cache folder ( if doesn't exist )

    if( !QFile::exists( cBuildPath ) || !QFile::exists( cCachePath ) )
    {
        m_outPane->appendLine( "\n    ERROR: Build folders NOT found at:\n    "+m_buildPath );
        QApplication::restoreOverrideCursor();
        return -1;
    }
    cBuildPath = addQuotes( cBuildPath );
    cCachePath = addQuotes( cCachePath );

    QString boardSource;
    QString boardName = m_board.toLower();

    if( boardName == "custom" )
    {
        boardName = m_customBoard;
        boardSource = "Custom ";
    }else{
        if( boardName == "duemilanove" ) boardName = "diecimila";
        else if( boardName == "mega" )   boardName = "megaADK";
        boardName = "arduino:avr:"+boardName;
        boardSource = "Arduino";
    }

    QString command = addQuotes( m_arduinoPath+m_builder );
    if( m_version == 1 )
    {
        QString hardware   = addQuotes( m_arduinoPath+"hardware" );
        QString toolsBuild = addQuotes( m_arduinoPath+"tools-builder" );
        QString toolsAvr   = addQuotes( m_arduinoPath+"hardware/tools/avr" );
        QString libraries  = addQuotes( m_arduinoPath+"libraries" );
        QString userLibrar;
        QString userHardwa = "";

        if( !m_sketchBook.isEmpty() ){
            if( m_inclPath.isEmpty() ) userLibrar = addQuotes( m_sketchBook+"/libraries" );
            else                       userLibrar = addQuotes( m_inclPath );

            if( QDir( m_sketchBook+"/hardware" ).exists() )
                userHardwa = addQuotes( m_sketchBook+"/hardware" );
        }

        command += " -compile";
        //if( debug ) command += " -prefs={compiler.optimization_flags=-Og"};
        command += " -hardware "+hardware;
        if( !userHardwa.isEmpty() ) command += " -hardware "+userHardwa;

        command += " -tools "+toolsBuild;
        command += " -tools "+toolsAvr;
        command += " -built-in-libraries "+libraries;
        if( !userLibrar.isEmpty() ) command += " -libraries "+userLibrar;

        command += " -fqbn="+boardName;
        command += " -build-path "+cBuildPath;
        command += " -build-cache "+cCachePath;
    }
    else if( m_version == 2 )
    {
        command += " compile";
        command += " --no-color";
        /// if( debug ) command += " --optimize-for-debug"; // Maybe problems in Arduino 2.2.1: Mapping Flash to Source... 0 lines mapped
        command += " --fqbn="+boardName;
        command += " --build-path "+cBuildPath;
        command += " --build-cache-path "+cCachePath;
        if( !m_inclPath.isEmpty() )
            command += " --libraries "+addQuotes( m_inclPath );
    }
    // Amperix: Arduino zahteva, da se mapa skice imenuje enako kot datoteka. Če uporabnik datoteke ni
    // shranil v tako mapo, jo samodejno kopiramo v začasno mapo s pravim imenom (številke vrstic ostanejo enake).
    QString sketchFile = m_file;
    QString sketchDir  = QFileInfo( m_file ).absolutePath();
    if( QDir( sketchDir ).dirName() != m_fileName )
    {
        QString tmpRoot = m_buildPath+"/sketch";
        QDir( tmpRoot ).removeRecursively();
        QString tmpDir = tmpRoot+"/"+m_fileName;
        QDir().mkpath( tmpDir );
        sketchFile = tmpDir+"/"+m_fileName+m_fileExt;
        if( !QFile::copy( m_file, sketchFile ) )
        {
            m_outPane->appendLine( "\n    Napaka: datoteke ni mogoče kopirati v začasno mapo:\n    "+tmpDir );
            QApplication::restoreOverrideCursor();
            return -1;
        }
    }
    command += " "+addQuotes( sketchFile );
    m_firmware = "";

    m_outPane->appendLine( "Prevajam "+m_fileName+m_fileExt+" za ploščo "+boardSource+" "+boardName+" ..." );
    m_compProcess.start( command );
    m_compProcess.waitForFinished(-1);

    int error = report( sketchFile );
    if( error == 0 ) compiled( m_buildPath+"/build/"+m_fileName+".ino.hex");

    QApplication::restoreOverrideCursor();
    return error;
}

// Amperix: pregleden izpis prevajanja namesto surovega izpisa arduino-cli.
// Vrne 0 ob uspehu, številko vrstice prve napake ali -1, če prevajanje ni uspelo brez znane vrstice.
int InoDebugger::report( QString sketchFile )
{
    QString out = QString::fromUtf8( m_compProcess.readAllStandardOutput() );
    QString err = QString::fromUtf8( m_compProcess.readAllStandardError() );
    QStringList lines = (out+"\n"+err).split("\n");
    for( QString& l : lines ) l = l.trimmed().isEmpty() ? "" : l.remove("\r");

    QString shortName = m_fileName+m_fileExt;
    QString tmpPath   = QDir::fromNativeSeparators( sketchFile );

    QRegularExpression diagRx( "^(.+?):(\\d+):(\\d+): (fatal error|error|warning): (.*)$" );
    QRegularExpression progRx( "Sketch uses (\\d+) bytes \\((\\d+)%\\) of program storage space" );
    QRegularExpression varRx ( "Global variables use (\\d+) bytes \\((\\d+)%\\)" );

    int firstError = 0, warnings = 0, errors = 0;
    QString progInfo, varInfo, details, rest;

    for( int i=0; i<lines.size(); ++i )
    {
        QString line = lines.at( i );
        if( line.isEmpty() ) continue;
        if( line.contains( "has been deprecated" ) ) continue;       // opozorilo o zastarelem stikalu
        if( line.startsWith( "Used library" ) || line.startsWith( "Used platform" ) ) { // tabela knjižnic
            i++; while( i < lines.size() && !lines.at(i).isEmpty() ) i++;
            continue;
        }
        QRegularExpressionMatch m = progRx.match( line );
        if( m.hasMatch() ) { progInfo = m.captured(1)+" B ("+m.captured(2)+" % programskega pomnilnika)"; continue; }
        m = varRx.match( line );
        if( m.hasMatch() ) { varInfo = m.captured(1)+" B ("+m.captured(2)+" % pomnilnika za spremenljivke)"; continue; }

        m = diagRx.match( line );
        if( m.hasMatch() && QDir::fromNativeSeparators( m.captured(1) ).endsWith( shortName ) )
        {
            int  ln   = m.captured(2).toInt();
            bool isErr = m.captured(4) != "warning";
            QString msg = m.captured(5);
            if( isErr ) { errors++; if( !firstError ) firstError = ln; m_editor->addError( ln ); }
            else        { warnings++; m_editor->addWarning( ln ); }

            details += QString( "\n  %1 v vrstici %2:\n    %3\n" ).arg( isErr ? "NAPAKA" : "Opozorilo" ).arg( ln ).arg( msg );
            QString hint = hintFor( msg );
            if( !hint.isEmpty() ) details += "    Namig: "+hint+"\n";
            // vrstica kode in kazalec ^~~~
            if( i+2 < lines.size() && lines.at(i+2).contains("^") )
            {
                details += "    "+lines.at(i+1).trimmed()+"\n";
                i += 2;
            }
            continue;
        }
        if( line.startsWith( "Error during build" ) || line.startsWith( "exit status" ) ) continue;
        if( line.startsWith( "Compilation failed" ) ) continue;
        if( line.contains( "Please see" ) ) continue;
        rest += "  "+QString( line ).replace( tmpPath, shortName ).replace( QDir::toNativeSeparators( tmpPath ), shortName )+"\n";
    }

    int exitCode = m_compProcess.exitCode();
    bool failed = ( exitCode != 0 ) || ( errors > 0 );

    if( !failed )
    {
        QString msg = "Prevedeno brez napak";
        if( warnings ) msg += QString( " (%1 opozoril)" ).arg( warnings );
        m_outPane->appendLine( "\n  "+msg+"." );
        if( !progInfo.isEmpty() ) m_outPane->appendLine( "  Program: "+progInfo );
        if( !varInfo.isEmpty() )  m_outPane->appendLine( "  Spremenljivke: "+varInfo );
        if( !details.isEmpty() )  m_outPane->appendLine( details );
        QFile f( m_file );
        if( f.open( QIODevice::ReadOnly ) )
        {
            QString code = QString::fromUtf8( f.readAll() );
            if( code.contains( "LED_BUILTIN" ) || code.contains( QRegularExpression( "\\b13\\b" ) ) )
                m_outPane->appendLine( "\n  Vgrajena LED (pin 13, LED_BUILTIN) je rumen kvadratek ob pinu 13 na plošči.\n"
                                       "  Sveti, ko je pin 13 v stanju HIGH." );
        }
        m_outPane->appendLine( "" );
        return 0;
    }

    m_outPane->appendLine( "\n  PREVAJANJE NI USPELO." );
    if( !details.isEmpty() ) m_outPane->appendLine( details );
    if( !rest.isEmpty() )
    {
        // nerazčlenjen izpis (npr. manjkajoče jedro, napaka orodja): pokaži ga, a z namigom
        if( rest.contains( "platform not installed" ) || rest.contains( "not found: platform" ) )
            rest += "\n  Namig: jedro Arduino AVR ni nameščeno. V Arduino IDE odpri Tools > Board > Boards Manager\n"
                    "  in namesti »Arduino AVR Boards«. Nato poskusi znova.\n";
        m_outPane->appendLine( rest );
    }
    m_outPane->appendLine( "" );
    return firstError ? firstError : -1;
}

// Namigi za najpogostejše napake začetnikov.
QString InoDebugger::hintFor( QString msg )
{
    if( msg.contains( "was not declared in this scope" ) )
        return "ime ni znano: črkovna napaka ali manjka deklaracija spremenljivke/funkcije.";
    if( msg.contains( "expected ';'" ) )
        return "manjka podpičje ; (pogosto na koncu prejšnje vrstice).";
    if( msg.contains( "expected '}'" ) || msg.contains( "expected declaration before" ) )
        return "zaklepaji { } se ne ujemajo.";
    if( msg.contains( "expected ')'" ) )
        return "manjka zaklepaj ) ali vejica v klicu.";
    if( msg.contains( "does not name a type" ) )
        return "neznan tip ali ukaz zunaj funkcije; preveri črkovanje ali manjkajoči #include.";
    if( msg.contains( "no matching function" ) )
        return "funkcija je klicana z napačnimi argumenti.";
    if( msg.contains( "stray" ) )
        return "nepričakovan znak v kodi (npr. »pametni« narekovaj ob kopiranju).";
    if( msg.contains( "undefined reference to `setup'" ) || msg.contains( "undefined reference to `loop'" ) )
        return "manjka funkcija void setup() ali void loop().";
    return "";
}

bool InoDebugger::postProcess()
{
    QString oldBuildPath = m_buildPath;
    QString oldFileName  = m_fileName;

    m_buildPath = m_buildPath+"/build/";
    m_fileName  = m_fileName+".ino";

    bool ok = AvrGccDebugger::postProcess();

    m_buildPath = oldBuildPath;
    m_fileName  = oldFileName;
    return ok;
}

void InoDebugger::compilerProps()
{
    Compiler::compilerProps();
    m_propDialog->showProp("CustomBoard", m_board == "Custom" );
}

void InoDebugger::setBoard( QString board )
{
    m_board = board;
    if( m_propDialog )
        m_propDialog->showProp("CustomBoard", board == "Custom" );
}
