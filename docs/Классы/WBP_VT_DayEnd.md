---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_DayEnd

Проводит игрока через обмен Остатков и чтение ночного Кошмара.

**Рабочая сборка.** Отдельный Blueprint `WBP_VT_DayEnd` не создаётся. Его роль выполняет `UVTWorkshopRoot` в `VTOfferings.cpp` и `VTVision.cpp`. Контроллер передаёт ввод в `UpdateOfferings`. В дни 1 и 2 `UVTRunSession::TryRest` открывает обмен. Игрок переносит пару Остатков на алтарь (`Word`) или в ящик (`FreeProbe`). «Далее», Enter или пробел запускают `BeginOfferingExit`. Через 1,4 с `TryFinishOfferings` фиксирует видение. «Пробудиться» завершает сон через `TryCompleteNightmare`. В день 3 отдых сразу открывает финал.

Ниже приведён целевой контракт отдельного виджета и его делегатов.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Вечерний обмен определяет, какие награды игрок унесёт из этого дня.

В режиме обмена экран показывает предложения за Остатки. OnOfferRequested передаёт выбранный OfferId, а Session.TryBuyOffering проверяет покупку. OnOfferingsFinished сообщает, что игрок закончил обмен.

Для первой и второй ночи затем показывается Кошмар в другом режиме этого же виджета. OnNightmareFinished завершает чтение и сон через сессию. После третьего дня выбирается финал вместо новой ночи.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_DayEnd.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_DayEnd.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_DayEnd.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_DayEnd.OnOfferRequested

`OnOfferRequested(OfferId: Name)` · Event Dispatcher

**Условие отправки.** Купить предложение.

**Получатель.** WBP_VT_Root → контроллер → Session. TryBuyOffering; повторная покупка разрешена.

### WBP_VT_DayEnd.OnOfferingsFinished

`OnOfferingsFinished()` · Event Dispatcher

**Условие отправки.** Закончить обмен.

**Получатель.** WBP_VT_Root → контроллер → Session. TryFinishOfferings открывает видения только после дней 1 и 2. В день 3 этот экран не создаётся.

### WBP_VT_DayEnd.OnNightmareFinished

`OnNightmareFinished()` · Event Dispatcher

**Условие отправки.** Завершить чтение и сон.

**Получатель.** WBP_VT_Root → контроллер → Session. TryCompleteNightmare один раз.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/WBP_VT_Ending|WBP_VT_Ending]].
