/*
  ProtocoloLab - Protocolo LAB v1 para placas com framework Arduino
  =================================================================
  Mensagens de texto de uma linha, no estilo NMEA 0183, com unidades
  do SenML (RFC 8428). A especificacao completa esta em PROTOCOLO.md,
  na raiz do repositorio.

    $LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46

  - Controlador (envia):  MensagemLab   (LabEmissor.h)
  - Monitor (recebe):     labInterpretar / labProcurar (LabInterpretador.h)
*/
#pragma once

#include "LabProtocolo.h"
#include "LabEmissor.h"
#include "LabInterpretador.h"
