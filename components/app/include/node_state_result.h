#pragma once

#include <cstdint>

/*
 * NodeStateResult — результат показа НОРМАЛЬНОГО состояния узла на индикаторе.
 *
 * Ok == 0; остальные значения называют конкретную причину.
 * Ошибки железа сюда не попадают: они показываются кодами из node_error_blink.h.
 */
enum class NodeStateResult : uint8_t
{
    Ok = 0,
    UnknownState,   // для этого состояния нет строки в таблице
    LedNotReady,    // индикатор не инициализирован
    PriorityIgnored // сейчас показывается более приоритетный образец
};

/* Текст для логов. */
const char *nodeStateResultText(NodeStateResult result);
