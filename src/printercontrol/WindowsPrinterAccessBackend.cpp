/*
 * WindowsPrinterAccessBackend.cpp - locks printing on Windows by disabling the print spooler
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

#include <vector>

#include <windows.h>

#include "WindowsPrinterAccessBackend.h"
#include "VeyonCore.h"

namespace {

constexpr const wchar_t* SpoolerServiceName = L"Spooler";
constexpr DWORD ServiceTimeoutMs = 30 * 1000;
constexpr DWORD ServicePollIntervalMs = 250;

// RAII wrapper for SC_HANDLE
class ScopedServiceHandle
{
public:
	explicit ScopedServiceHandle( SC_HANDLE handle ) :
		m_handle( handle )
	{
	}

	~ScopedServiceHandle()
	{
		if( m_handle )
		{
			CloseServiceHandle( m_handle );
		}
	}

	ScopedServiceHandle( ScopedServiceHandle&& other ) noexcept :
		m_handle( other.m_handle )
	{
		other.m_handle = nullptr;
	}

	ScopedServiceHandle( const ScopedServiceHandle& ) = delete;
	ScopedServiceHandle& operator=( const ScopedServiceHandle& ) = delete;
	ScopedServiceHandle& operator=( ScopedServiceHandle&& ) = delete;

	SC_HANDLE get() const
	{
		return m_handle;
	}

	explicit operator bool() const
	{
		return m_handle != nullptr;
	}

private:
	SC_HANDLE m_handle;
};



bool queryServiceState( SC_HANDLE service, DWORD& state )
{
	SERVICE_STATUS_PROCESS status{};
	DWORD bytesNeeded = 0;
	if( QueryServiceStatusEx( service, SC_STATUS_PROCESS_INFO, reinterpret_cast<LPBYTE>( &status ),
							  sizeof(status), &bytesNeeded ) == false )
	{
		return false;
	}

	state = status.dwCurrentState;
	return true;
}



bool waitForServiceState( SC_HANDLE service, DWORD desiredState )
{
	const auto start = GetTickCount64();
	DWORD state = 0;

	while( queryServiceState( service, state ) )
	{
		if( state == desiredState )
		{
			return true;
		}

		if( GetTickCount64() - start > ServiceTimeoutMs )
		{
			vWarning() << "PrinterControl: timeout while waiting for service state" << desiredState
					   << "(current state:" << state << ")";
			return false;
		}

		Sleep( ServicePollIntervalMs );
	}

	vWarning() << "PrinterControl: QueryServiceStatusEx() failed with error" << GetLastError();
	return false;
}



void stopDependentServices( SC_HANDLE serviceManager, SC_HANDLE service )
{
	DWORD bytesNeeded = 0;
	DWORD count = 0;

	// first call only determines the required buffer size
	if( EnumDependentServicesW( service, SERVICE_ACTIVE, nullptr, 0, &bytesNeeded, &count ) ||
		GetLastError() != ERROR_MORE_DATA )
	{
		return; // no active dependent services
	}

	std::vector<BYTE> buffer( bytesNeeded );
	auto dependencies = reinterpret_cast<LPENUM_SERVICE_STATUSW>( buffer.data() );

	if( EnumDependentServicesW( service, SERVICE_ACTIVE, dependencies, bytesNeeded,
								&bytesNeeded, &count ) == false )
	{
		vWarning() << "PrinterControl: EnumDependentServices() failed with error" << GetLastError();
		return;
	}

	for( DWORD i = 0; i < count; ++i )
	{
		ScopedServiceHandle dependentService( OpenServiceW( serviceManager, dependencies[i].lpServiceName,
															 SERVICE_STOP | SERVICE_QUERY_STATUS ) );
		if( dependentService )
		{
			SERVICE_STATUS status{};
			if( ControlService( dependentService.get(), SERVICE_CONTROL_STOP, &status ) )
			{
				waitForServiceState( dependentService.get(), SERVICE_STOPPED );
			}
		}
	}
}



bool setServiceStartType( SC_HANDLE service, DWORD startType )
{
	if( ChangeServiceConfigW( service, SERVICE_NO_CHANGE, startType, SERVICE_NO_CHANGE,
							  nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr ) == false )
	{
		vWarning() << "PrinterControl: ChangeServiceConfig() failed with error" << GetLastError();
		return false;
	}

	return true;
}



bool queryServiceStartType( SC_HANDLE service, DWORD& startType )
{
	DWORD bytesNeeded = 0;
	QueryServiceConfigW( service, nullptr, 0, &bytesNeeded );
	if( GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytesNeeded == 0 )
	{
		return false;
	}

	std::vector<BYTE> buffer( bytesNeeded );
	auto config = reinterpret_cast<LPQUERY_SERVICE_CONFIGW>( buffer.data() );
	if( QueryServiceConfigW( service, config, bytesNeeded, &bytesNeeded ) == false )
	{
		return false;
	}

	startType = config->dwStartType;
	return true;
}



ScopedServiceHandle openServiceManager( DWORD access )
{
	ScopedServiceHandle serviceManager( OpenSCManagerW( nullptr, nullptr, access ) );
	if( !serviceManager )
	{
		vWarning() << "PrinterControl: OpenSCManager() failed with error" << GetLastError();
	}
	return serviceManager;
}

}



bool WindowsPrinterAccessBackend::lockPrinters()
{
	auto serviceManager = openServiceManager( SC_MANAGER_CONNECT );
	if( !serviceManager )
	{
		return false;
	}

	ScopedServiceHandle spooler( OpenServiceW( serviceManager.get(), SpoolerServiceName,
											   SERVICE_STOP | SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG |
											   SERVICE_CHANGE_CONFIG | SERVICE_ENUMERATE_DEPENDENTS ) );
	if( !spooler )
	{
		vWarning() << "PrinterControl: OpenService(Spooler) failed with error" << GetLastError();
		return false;
	}

	// disable first so that nothing can start the spooler again while we stop it
	if( setServiceStartType( spooler.get(), SERVICE_DISABLED ) == false )
	{
		return false;
	}

	DWORD state = 0;
	if( queryServiceState( spooler.get(), state ) && state == SERVICE_STOPPED )
	{
		return true;
	}

	stopDependentServices( serviceManager.get(), spooler.get() );

	SERVICE_STATUS status{};
	if( ControlService( spooler.get(), SERVICE_CONTROL_STOP, &status ) == false )
	{
		const auto error = GetLastError();
		// not running or already stopping: just wait for the final state below
		if( error != ERROR_SERVICE_NOT_ACTIVE && error != ERROR_SERVICE_CANNOT_ACCEPT_CTRL )
		{
			vWarning() << "PrinterControl: stopping the spooler failed with error" << error;
			return false;
		}
	}

	return waitForServiceState( spooler.get(), SERVICE_STOPPED );
}



bool WindowsPrinterAccessBackend::unlockPrinters()
{
	auto serviceManager = openServiceManager( SC_MANAGER_CONNECT );
	if( !serviceManager )
	{
		return false;
	}

	ScopedServiceHandle spooler( OpenServiceW( serviceManager.get(), SpoolerServiceName,
											   SERVICE_START | SERVICE_QUERY_STATUS | SERVICE_CHANGE_CONFIG ) );
	if( !spooler )
	{
		vWarning() << "PrinterControl: OpenService(Spooler) failed with error" << GetLastError();
		return false;
	}

	if( setServiceStartType( spooler.get(), SERVICE_AUTO_START ) == false )
	{
		return false;
	}

	if( StartServiceW( spooler.get(), 0, nullptr ) == false &&
		GetLastError() != ERROR_SERVICE_ALREADY_RUNNING )
	{
		vWarning() << "PrinterControl: starting the spooler failed with error" << GetLastError();
		return false;
	}

	return waitForServiceState( spooler.get(), SERVICE_RUNNING );
}



bool WindowsPrinterAccessBackend::isLocked() const
{
	auto serviceManager = openServiceManager( SC_MANAGER_CONNECT );
	if( !serviceManager )
	{
		return false;
	}

	ScopedServiceHandle spooler( OpenServiceW( serviceManager.get(), SpoolerServiceName, SERVICE_QUERY_CONFIG ) );
	if( !spooler )
	{
		return false;
	}

	DWORD startType = 0;
	return queryServiceStartType( spooler.get(), startType ) && startType == SERVICE_DISABLED;
}
