---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# BPI_VT_Interactable

**В рабочей лавке.** Это контракт для игровых объектов визита. Сейчас выбор декора работает через PickAt, теги LV_ и локальный Trigger. При подключении интерфейса исключить повторную обработку того же клика. [[Разделы/16. Рабочая сборка лавки|Рабочая сборка лавки]].

## Контракт полного демо

Задаёт общий способ узнать доступность объекта, выделить его и обработать клик.

## Сценарий работы

Контроллер находит объект под курсором и проверяет, реализует ли он этот интерфейс. Через GetInteractionInfo он узнаёт доступность действия, через SetInteractionFocus управляет выделением, а по клику вызывает Interact.

Интерфейс задаёт общие входы и выходы для разных объектов. Конкретное поведение сосуда, книги или атанора реализовано в соответствующем Blueprint; собственных полей и экземпляра у интерфейса нет.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `BlueprintInterface` |
| План размещения ассета | `Content/VT/Gameplay/Interfaces/BPI_VT_Interactable.uasset` |
| Кто создаёт и хранит объект | Экземпляра нет; интерфейс реализует [[Классы/BP_VT_Interactable\|BP_VT_Interactable]]. |
| Жизненный цикл | У интерфейса нет полей, компонентов и делегатов. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Методы и функции

### BPI_VT_Interactable.GetInteractionInfo

`Controller: BP_VT_PlayerController → Info: ST_VT_InteractionInfo` · Сигнатура Blueprint Interface

Только запрос; UI показывает доступность.

### BPI_VT_Interactable.SetInteractionFocus

`bFocused: Boolean → void` · Сигнатура Blueprint Interface

Визуальное выделение без изменения игры.

### BPI_VT_Interactable.Interact

`Controller: BP_VT_PlayerController → void` · Сигнатура Blueprint Interface

Проверка и передача команды; повторная проверка в Session.

## Связанные карточки

[[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_Interactable|BP_VT_Interactable]], [[Классы/BP_VT_SubstanceJar|BP_VT_SubstanceJar]], [[Классы/BP_VT_Book|BP_VT_Book]].
