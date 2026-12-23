/*=============================================================================

  System commands header.

=============================================================================*/

// [EN] System commands header and license block.
// [RU] Заголовок и лицензийный блок системных команд.

#ifndef __SYS_CMDS_H__
#define __SYS_CMDS_H__

/*
=============================================================================

  File overview (SysCmds.h): declares the small subset of system command helpers
  shared across the game module. Here it only exposes D_DrawDebugLines(), which
  flushes accumulated per-frame debug lines (debugLines list) into the renderer.
  The actual console commands are registered/implemented in SysCmds.cpp; this
  header is internal glue, not for mod scripting.

=============================================================================*/

// [EN] File overview (SysCmds.h): declares the small subset of system command
//      helpers shared across the game module. Here it only exposes
//      D_DrawDebugLines(), which flushes accumulated per-frame debug lines
//      (debugLines list) into the renderer. The actual console commands are
//      registered/implemented in SysCmds.cpp; this header is internal glue, not
//      for mod scripting.
// [RU] ����� ����� (SysCmds.h): ��������� ��������� ������������ ��������� ����������, ����� ���
//      ��������. ����� �������������� ������ D_DrawDebugLines(), ������� ����������� ���������
//      ��������� ����������� ����������� ����������� ������� ������������ debugLines
//      ����� �������. ����� �������������� �������������� ����������� ��������������
//      ��������� ������� � ���������� �������, ��������� ������� ������� ������� �
//      ����������� ��������� ������������ ������������ SysCmds.cpp; ���� ����������� �
//      ��������� �������� ��������, �� ��� �������� ������� �� mod �������������.

/*
==================
[EN] D_DrawDebugLines: called once per rendered game frame to draw every active
     debug line queued via gameRenderWorld->DebugLine (or DebugArrow). Each queued
     line is drawn with its color, start/end points and lifetime; lines blink using
     bit 9 of gameLocal.time and may draw arrowheads. No parameters or return value;
     has rendering side effects and consumes/ages expired debug lines.
[RU] D_DrawDebugLines: ���������� ��� �������������� ������� �������, ����� ���������� ���
     ���������� �����, ����� ���������� ������������ �����, ��������� ������� ���������.
     ����� ��������� ����������� �����, ����������� ��������� arrowheads. ����� �������� �
     ��������; ����� �������� �������������� gameLocal.time, ��������� ��������������/��������
     ���������� �����. ��� ���������� �������������� rendering side effects и �����������
     ��������������/�������� ������������������� debug lines.
==================
*/

void D_DrawDebugLines( void );

#endif /* !__SYS_CMDS_H__ */