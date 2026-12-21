---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_Ending

Показывает итог прохождения и позволяет вернуться в меню.

**В рабочей лавке.** Контракт реализован внутри UVTWorkshopRoot в VTEnding.cpp. Сессия фиксирует результат, контроллер блокирует лавку, а ActivateEnding переводит заголовок в эпилог и после второго подтверждения вызывает ReturnToTitle. Отдельный Blueprint экрана описан ниже как целевой вариант.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Экран показывает итог текущего прохождения.

После перехода прохождения в Ending контроллер выбирает финальный экран. Render показывает итог из PlayerView; само условие финала уже определено сессией и правилами.

Нажатие перехода в меню отправляет OnMenuRequested через Root контроллеру. Виджет не пересчитывает успешные визиты и не записывает прохождение на диск.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Ending.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_Ending.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_Ending.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_Ending.OnMenuRequested

`OnMenuRequested()` · Event Dispatcher

**Условие отправки.** В главное меню.

**Получатель.** WBP_VT_Root → [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]. ReturnToMainMenu без сохранения.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BFL_VT_RunRules|BFL_VT_RunRules]].
