/*=============================================================================

  Game window implementation.

=============================================================================*/

// [EN] Game window implementation file.
// [RU] Файл реализации игры окна.

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "DeviceContext.h"
#include "Window.h"
#include "UserInterfaceLocal.h"
#include "GameWindow.h"

/*
==============
idGameWindowProxy::idGameWindowProxy

  Constructor: just forwards the device context and GUI to idWindow; the
  proxy has no extra state of its own.
*/

// [EN] Constructor: just forwards the device context and GUI to idWindow; the
//      proxy has no extra state of its own.
// [RU] Конструктор: ������ ������� ������� ������ � GUI �������� idWindow;
//      ����������� ����� � ������.
idGameWindowProxy::idGameWindowProxy( idDeviceContext *d, idUserInterfaceLocal *g ) : idWindow( d, g ) {}

/*
==============
idGameWindowProxy::Draw

  Stub implementation: this window type is not implemented in the original
  source, so it only prints a TODO message to the console/log.

==============
*/

// [EN] Stub implementation: this window type is not implemented in the original
//      source, so it only prints a TODO message to the console/log.
// [RU] ���������� ��� ������������� ������������� ������������� ������������� ��������������
// @param time [EN] current GUI time in ms / [RU] ������� ����� GUI � ��
// @param x    [EN] horizontal position hint / [RU] ��������� �� X
// @param y    [EN] vertical position hint / [RU] ��������� �� Y
void idGameWindowProxy::Draw( int time, float x, float y ) {
	// [EN] No drawing is implemented for this placeholder. / [RU] ��������� ��� ���� ������������ �� �������������.
	common->Printf( "TODO: idGameWindowProxy::Draw\n" );
}