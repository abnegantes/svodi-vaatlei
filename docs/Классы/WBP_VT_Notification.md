---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_Notification

**Рабочая сборка.** В UVTWorkshopRoot уже есть FVTJournal. Его поля Known и Notes хранят выданные ключи и ожидающие закладки. Отдельный экземпляр WBP_VT_Notification в игре не создаётся. Ниже приведён проектный контракт.

Показывает уведомление об открытии и позволяет перейти к записи книги.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Сообщение об открытии сопровождает пополнение книги.

Закладки одного размера появляются слева направо вверху экрана. В ряду помещается шесть закладок. Стрелка переключает группы. При первом показе новых закладок один раз звучит `18_Finding`. Крестик убирает только выбранную закладку и сохраняет запись непрочитанной. «Открыть» ведёт к её развороту. Просмотр разворота любым путём убирает закладки показанных записей. Остальные остаются до прочтения, ручного закрытия или новой игры. При выходе из книги игрок возвращается к прежнему занятию.

OnOpenEntryRequested передаёт ID записи. DismissCurrent передаёт ID выбранной закладки в OnDismissRequested.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Notification.uasset` |
| Кто создаёт и хранит объект | Создаёт [[Классы/WBP_VT_Root\|WBP_VT_Root]]; удерживает в NotificationWidget отдельно от экранов. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_Notification.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

### WBP_VT_Notification.VisibleNotificationId

`Guid` — ID выбранной закладки в проектном контракте. В сборке FVTJournal::FNote хранит Entry, Title, Detail, Announced и Viewed. FirstNote задаёт начало видимой группы.

## Методы и функции

### WBP_VT_Notification.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

### WBP_VT_Notification.ShowNotification

`Notification: ST_VT_Notification → void`

Добавить уникальную закладку в конец ряда. При повторном показе сохранить порядок.

**Вызов.** WBP_VT_Root при показе новой заметки.

### WBP_VT_Notification.DismissCurrent

`() → void` · Custom Event

Отправить OnDismissRequested с ID выбранной закладки.

**Вызов.** нажатие крестика.

## Делегаты и подписчики

### WBP_VT_Notification.OnOpenEntryRequested

`OnOpenEntryRequested(EntryId: Name)` · Event Dispatcher

**Условие отправки.** Открыть книгу по записи.

**Получатель.** WBP_VT_Root → [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]. OpenScreen(Book), выбрать EntryId; при показе пометить разделы прочитанными.

### WBP_VT_Notification.OnDismissRequested

`OnDismissRequested(NotificationId: Guid)` · Event Dispatcher

**Условие отправки.** Ручное закрытие сохраняет текущее состояние чтения.

**Получатель.** WBP_VT_Root → контроллер → Session. TryAcknowledgeNotification; флаги чтения книги не изменять.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/WBP_VT_Book|WBP_VT_Book]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]].
