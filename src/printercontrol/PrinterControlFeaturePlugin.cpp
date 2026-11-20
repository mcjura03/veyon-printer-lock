/*
 * PrinterControlFeaturePlugin.cpp - Veyon feature plugin for locking printers on student computers
 *
 * Veyon-Add-on "Drucker sperren" (PrinterControl)
 * Copyright (c) 2026 Julian Rahn [mcjura03]
 *
 * Structure based on ScreenLockFeaturePlugin / PowerControlFeaturePlugin
 * from Veyon - https://veyon.io
 * Copyright (c) 2017-2026 Tobias Junghans <tobydox@veyon.io>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "CommandLineIO.h"
#include "ComputerControlInterface.h"
#include "FeatureMessage.h"
#include "PrinterAccessBackend.h"
#include "PrinterControlFeaturePlugin.h"
#include "VeyonServerInterface.h"


PrinterControlFeaturePlugin::PrinterControlFeaturePlugin( QObject* parent ) :
	QObject( parent ),
	// toolbar button in Veyon Master which opens a menu with the two actions below
	m_printerControlFeature( QStringLiteral("PrinterControl"),
							 Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
							 Feature::Uid( "cfa4215c-319a-4ac6-a744-200e485e92fd" ),
							 Feature::Uid(),
							 tr( "Drucker" ), {},
							 tr( "Drucker auf den ausgewählten Computern sperren oder freigeben. "
								 "Solange die Drucker gesperrt sind, können keine Druckaufträge erteilt werden." ),
							 QStringLiteral(":/printercontrol/printer.png") ),
	m_lockPrintersFeature( QStringLiteral("LockPrinters"),
						   Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
						   Feature::Uid( "33776392-e643-436f-b9d4-a7be89fd9435" ),
						   m_printerControlFeature.uid(),
						   tr( "Drucker sperren" ), {},
						   tr( "Drucken auf den ausgewählten Computern verhindern. "
							   "Die Sperre bleibt auch nach einem Neustart aktiv, bis die Drucker wieder freigegeben werden." ),
						   QStringLiteral(":/printercontrol/printer-locked.png") ),
	m_unlockPrintersFeature( QStringLiteral("UnlockPrinters"),
							 Feature::Flag::Action | Feature::Flag::Master | Feature::Flag::Service,
							 Feature::Uid( "b01e315a-9bad-48be-890b-39c0a456af83" ),
							 m_printerControlFeature.uid(),
							 tr( "Drucker freigeben" ), {},
							 tr( "Drucken auf den ausgewählten Computern wieder erlauben." ),
							 QStringLiteral(":/printercontrol/printer-unlocked.png") ),
	// status-only feature: reported as active by Veyon Server while printing is
	// locked, so Veyon Master shows an overlay icon on the computer tile
	m_printersLockedFeature( QStringLiteral("PrintersLocked"),
							 Feature::Flag::Meta | Feature::Flag::Master | Feature::Flag::Service,
							 Feature::Uid( "a5282dfa-869d-4330-adc6-3d0b68a61335" ),
							 Feature::Uid(),
							 tr( "Drucker gesperrt" ), {},
							 tr( "Drucken ist auf diesem Computer gesperrt." ),
							 QStringLiteral(":/printercontrol/printer-locked.png") ),
	m_features( { m_printerControlFeature, m_lockPrintersFeature,
				  m_unlockPrintersFeature, m_printersLockedFeature } ),
	m_commands( {
		{ QStringLiteral("lock"), tr( "Alle Drucker auf diesem Computer sperren" ) },
		{ QStringLiteral("unlock"), tr( "Alle Drucker auf diesem Computer freigeben" ) },
		{ QStringLiteral("status"), tr( "Anzeigen, ob die Drucker auf diesem Computer gesperrt sind" ) },
	} )
{
	// lock/unlock operations are serialized and never block the server's event loop
	m_threadPool.setMaxThreadCount( 1 );
}



PrinterControlFeaturePlugin::~PrinterControlFeaturePlugin()
{
	m_threadPool.waitForDone();
}



QStringList PrinterControlFeaturePlugin::commands() const
{
	return m_commands.keys();
}



QString PrinterControlFeaturePlugin::commandHelp( const QString& command ) const
{
	return m_commands.value( command );
}



bool PrinterControlFeaturePlugin::controlFeature( Feature::Uid featureUid, Operation operation,
												  const QVariantMap& arguments,
												  const ComputerControlInterfaceList& computerControlInterfaces )
{
	Q_UNUSED(arguments)

	if( hasFeature( featureUid ) == false || operation == Operation::Initialize )
	{
		return false;
	}

	// "start" on the lock feature (or the parent feature) locks,
	// "start" on the unlock feature or "stop" on any of our features unlocks
	const auto lock = operation == Operation::Start &&
					  ( featureUid == m_lockPrintersFeature.uid() || featureUid == m_printerControlFeature.uid() );

	if( lock )
	{
		// never lock the teacher's own computer, even if it is listed in the room
		auto targets = computerControlInterfaces;
		targets.removeLocalHostInterfaces();

		sendFeatureMessage( FeatureMessage{ m_lockPrintersFeature.uid(), Command::Lock }, targets );
	}
	else
	{
		sendFeatureMessage( FeatureMessage{ m_unlockPrintersFeature.uid(), Command::Unlock },
							computerControlInterfaces );
	}

	return true;
}



bool PrinterControlFeaturePlugin::handleFeatureMessage( VeyonServerInterface& server,
														const MessageContext& messageContext,
														const FeatureMessage& message )
{
	Q_UNUSED(server)
	Q_UNUSED(messageContext)

	if( message.featureUid() == m_lockPrintersFeature.uid() &&
		message.command<Command>() == Command::Lock )
	{
		setLockedAsync( true );
		return true;
	}

	if( message.featureUid() == m_unlockPrintersFeature.uid() &&
		message.command<Command>() == Command::Unlock )
	{
		setLockedAsync( false );
		return true;
	}

	return false;
}



bool PrinterControlFeaturePlugin::isFeatureActive( VeyonServerInterface& server, Feature::Uid featureUid ) const
{
	Q_UNUSED(server)

	return featureUid == m_printersLockedFeature.uid() && isLockedCached();
}



CommandLinePluginInterface::RunResult PrinterControlFeaturePlugin::handle_help( const QStringList& arguments )
{
	Q_UNUSED(arguments)

	CommandLineIO::print( commandLineModuleHelp() );
	CommandLineIO::newline();

	for( auto it = m_commands.constBegin(); it != m_commands.constEnd(); ++it )
	{
		CommandLineIO::print( QStringLiteral("    %1 - %2").arg( it.key(), it.value() ) );
	}

	return NoResult;
}



CommandLinePluginInterface::RunResult PrinterControlFeaturePlugin::handle_lock( const QStringList& arguments )
{
	Q_UNUSED(arguments)

	if( backend().lockPrinters() )
	{
		CommandLineIO::print( tr( "Drucker gesperrt." ) );
		return Successful;
	}

	CommandLineIO::error( tr( "Sperren der Drucker fehlgeschlagen. Bitte den Befehl mit Administrator-/root-Rechten "
							  "ausführen und die Logdateien prüfen." ) );
	return Failed;
}



CommandLinePluginInterface::RunResult PrinterControlFeaturePlugin::handle_unlock( const QStringList& arguments )
{
	Q_UNUSED(arguments)

	if( backend().unlockPrinters() )
	{
		CommandLineIO::print( tr( "Drucker freigegeben." ) );
		return Successful;
	}

	CommandLineIO::error( tr( "Freigeben der Drucker fehlgeschlagen. Bitte den Befehl mit Administrator-/root-Rechten "
							  "ausführen und die Logdateien prüfen." ) );
	return Failed;
}



CommandLinePluginInterface::RunResult PrinterControlFeaturePlugin::handle_status( const QStringList& arguments )
{
	Q_UNUSED(arguments)

	CommandLineIO::print( backend().isLocked() ? tr( "Drucker sind gesperrt." ) : tr( "Drucker sind freigegeben." ) );
	CommandLineIO::print( tr( "Backend: %1" ).arg( backend().name() ) );

	return NoResult;
}



PrinterAccessBackend& PrinterControlFeaturePlugin::backend() const
{
	if( !m_backend )
	{
		m_backend = PrinterAccessBackend::create();
		vDebug() << "PrinterControl: using backend" << m_backend->name();
	}

	return *m_backend;
}



void PrinterControlFeaturePlugin::setLockedAsync( bool locked )
{
	auto& printerBackend = backend(); // create in the calling (main) thread

	m_threadPool.start( [this, &printerBackend, locked]() {
		const auto success = locked ? printerBackend.lockPrinters() : printerBackend.unlockPrinters();

		if( success )
		{
			vInfo() << "PrinterControl: printers" << ( locked ? "locked" : "unlocked" );
		}
		else
		{
			vCritical() << "PrinterControl: failed to" << ( locked ? "lock" : "unlock" ) << "printers";
		}

		m_stateCacheInvalid = true;
	} );
}



bool PrinterControlFeaturePlugin::isLockedCached() const
{
	if( m_stateCacheInvalid.exchange( false ) ||
		m_stateCacheTimer.isValid() == false ||
		m_stateCacheTimer.hasExpired( StateCacheTimeoutMs ) )
	{
		m_lockedCache = backend().isLocked();
		m_stateCacheTimer.restart();
	}

	return m_lockedCache;
}
