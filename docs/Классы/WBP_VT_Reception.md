---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_Reception

**В рабочей лавке.** Подсказки дверей, день и Око рисует UVTWorkshopRoot. Смена дня и приглашение проходят через UVTRunSession.

Показывает очередь посетителей и принимает запросы на приглашение и завершение дня.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Отсюда игрок приглашает очередного посетителя или переходит к завершению дня.

Render показывает текущую очередь и доступные действия. При приглашении посетителя OnInviteRequested передаёт VisitId через Root и контроллер; Session проверяет, что выбран именно следующий допустимый визит.

OnDayEndRequested запускает завершение дня. Если очередь ещё не закончена, требуется предусмотренное подтверждение пропуска; сами статусы оставшихся визитов меняет сессия.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Reception.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_Reception.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_Reception.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_Reception.OnInviteRequested

`OnInviteRequested(VisitId: Name)` · Event Dispatcher

**Условие отправки.** Пригласить следующего по фиксированному порядку; Session перепроверяет ID.

**Получатель.** WBP_VT_Root → контроллер → Session. TryInviteVisitor с текущей Revision; только следующий ID.

### WBP_VT_Reception.OnDayEndRequested

`OnDayEndRequested()` · Event Dispatcher

**Условие отправки.** Завершить день; незаконченная очередь требует отдельного подтверждения.

**Получатель.** WBP_VT_Root → контроллер → Session. Если очередь не пуста: подтверждение → TrySkipRemainingVisits; затем TryBeginDayEnd с обновлённой Revision.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/WBP_VT_Visit|WBP_VT_Visit]], [[Классы/WBP_VT_DayEnd|WBP_VT_DayEnd]].
