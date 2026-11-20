/*
 * ServerPathTest.cpp - exercises the Veyon Server code path of the PrinterControl plugin
 *
 * Veyon-Add-on "Drucker sperren" (PrinterControl)
 * Copyright (c) 2026 Julian Rahn [mcjura03]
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

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>

#include "FeatureManager.h"
#include "FeatureMessage.h"
#include "FeatureWorkerManager.h"
#include "MessageContext.h"
#include "VeyonCore.h"
#include "VeyonServerInterface.h"

class TestServer : public VeyonServerInterface
{
public:
	TestServer() : VeyonServerInterface( nullptr ), m_workerManager( *this ) {}
	FeatureWorkerManager& featureWorkerManager() override { return m_workerManager; }
	bool sendFeatureMessageReply( const MessageContext&, const FeatureMessage& ) override { return true; }
	int vncServerBasePort() const override { return 0; }
	void setMinimumFramebufferUpdateInterval( const MessageContext&, int ) override {}
private:
	FeatureWorkerManager m_workerManager;
};

// mirrors PrinterControlFeaturePlugin::Command
enum class Command { Lock, Unlock };

static const Feature::Uid LockUid( QStringLiteral("33776392-e643-436f-b9d4-a7be89fd9435") );
static const Feature::Uid UnlockUid( QStringLiteral("b01e315a-9bad-48be-890b-39c0a456af83") );
static const Feature::Uid StatusUid( QStringLiteral("a5282dfa-869d-4330-adc6-3d0b68a61335") );

static bool waitForState( TestServer& server, bool locked, int timeoutMs, qint64& elapsed )
{
	QElapsedTimer timer;
	timer.start();
	while( timer.elapsed() < timeoutMs )
	{
		QCoreApplication::processEvents();
		if( VeyonCore::featureManager().activeFeatures( server ).contains( StatusUid ) == locked )
		{
			elapsed = timer.elapsed();
			return true;
		}
		QThread::msleep( 50 );
	}
	return false;
}

int main( int argc, char** argv )
{
	QCoreApplication app( argc, argv );
	VeyonCore core( &app, VeyonCore::Component::Server, QStringLiteral("PrinterControlTest") );
	TestServer server;
	int failures = 0;
	qint64 elapsed = 0;

	const auto check = [&]( const char* what, bool ok ) {
		printf( "%-62s %s\n", what, ok ? "OK" : "FEHLER" );
		if( !ok ) { ++failures; }
	};

	check( "Ausgangszustand: PrintersLocked nicht aktiv",
		   VeyonCore::featureManager().activeFeatures( server ).contains( StatusUid ) == false );

	QElapsedTimer handlerTimer;
	handlerTimer.start();
	VeyonCore::featureManager().handleFeatureMessage( server, MessageContext{}, FeatureMessage{ LockUid, Command::Lock } );
	const auto handlerMs = handlerTimer.elapsed();
	check( "Sperr-Nachricht blockiert die Server-Eventloop nicht (<100 ms)", handlerMs < 100 );

	check( "Nach Sperren: PrintersLocked wird an Master gemeldet", waitForState( server, true, 15000, elapsed ) );
	printf( "    (Status nach %lld ms sichtbar)\n", static_cast<long long>( elapsed ) );

	VeyonCore::featureManager().handleFeatureMessage( server, MessageContext{}, FeatureMessage{ UnlockUid, Command::Unlock } );
	check( "Nach Freigeben: PrintersLocked nicht mehr aktiv", waitForState( server, false, 15000, elapsed ) );
	printf( "    (Status nach %lld ms sichtbar)\n", static_cast<long long>( elapsed ) );

	// a message with a mismatching command must be ignored
	VeyonCore::featureManager().handleFeatureMessage( server, MessageContext{}, FeatureMessage{ LockUid, Command::Unlock } );
	QThread::msleep( 1500 );
	check( "Ungültiges Kommando wird ignoriert",
		   VeyonCore::featureManager().activeFeatures( server ).contains( StatusUid ) == false );

	printf( "\n%s\n", failures == 0 ? "ALLE TESTS BESTANDEN" : "TESTS FEHLGESCHLAGEN" );
	return failures == 0 ? 0 : 1;
}
