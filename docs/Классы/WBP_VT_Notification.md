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

**Рабочая сборка.** Уведомления книги показывает FVTJournal. Переход открывает запись, закрытие сохраняет её непрочитанной. Ниже приведён проектный контракт.

Показывает уведомление об открытии и позволяет перейти к записи книги.

## Сценарий работы

[[03 Игровые системы#Meta — развитие прохождения|Meta]] · Сообщение об открытии сопровождает пополнение книги.

Когда появляется новая заметка, Root передаёт её в ShowNotification. Виджет запоминает видимый ID и запускает один таймер; повторный Render этого же сообщения не начинает отсчёт заново.

Нажатие на запись отправляет OnOpenEntryRequested. Ручное закрытие или окончание таймера вызывает DismissCurrent и OnDismissRequested с ID заметки. Закрытие убирает уведомление, но не отмечает текст книги прочитанным.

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

`Guid` — Сообщение, для которого запущен таймер; повторный Render его не перезапускает.

### WBP_VT_Notification.AutoDismissSeconds

`Float` — 5.0 — настраиваемое значение UI для прототипа; автором задано «несколько секунд».

### WBP_VT_Notification.DismissTimer

`TimerHandle` — Только UI; запускается при реальном показе, отменяется при скрытии/выходе.

## Методы и функции

### WBP_VT_Notification.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

### WBP_VT_Notification.ShowNotification

`Notification: ST_VT_Notification → void`

Запустить одноразовый таймер только для нового видимого ID.

**Вызов.** WBP_VT_Root при показе новой заметки.

### WBP_VT_Notification.DismissCurrent

`() → void` · Custom Event

Остановить таймер, отправить OnDismissRequested с текущим ID.

**Вызов.** таймер виджета или ручное закрытие.

## Делегаты и подписчики

### WBP_VT_Notification.OnOpenEntryRequested

`OnOpenEntryRequested(EntryId: Name)` · Event Dispatcher

**Условие отправки.** Открыть книгу по записи.

**Получатель.** WBP_VT_Root → [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]. OpenScreen(Book), выбрать EntryId; при показе пометить разделы прочитанными.

### WBP_VT_Notification.OnDismissRequested

`OnDismissRequested(NotificationId: Guid)` · Event Dispatcher

**Условие отправки.** Ручное закрытие или окончание таймера; не означает прочтение записи.

**Получатель.** WBP_VT_Root → контроллер → Session. TryAcknowledgeNotification; флаги чтения книги не изменять.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/WBP_VT_Book|WBP_VT_Book]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]].
