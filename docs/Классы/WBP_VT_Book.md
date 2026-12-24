---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/book
  - system/ui
---

# WBP_VT_Book

**Рабочая сборка.** Развороты рисует FVTJournal в UVTWorkshopRoot. Прочитанные разделы отмечает MarkBookRead в сессии. Ниже приведён проектный контракт.

Показывает открытые статьи и сообщает, какие разделы игрок прочитал.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] и [[03 Игровые системы#Meta — развитие прохождения|Meta]] · Чтение во время приёма помогает выбрать следующий опыт. Открытые статьи доступны и в последующих визитах.

Игрок открывает статью, и Render показывает только разрешённые разделы. OnSectionsRead передаёт EntryId и идентификаторы действительно показанных частей через Root и контроллер в Session.TryMarkBookRead.

OnCloseRequested закрывает книгу и возвращает прежний допустимый экран. Подготовленный опыт сохраняется; закрытие уведомления о статье само по себе не означает её прочтение.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Book.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_Book.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_Book.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_Book.OnSectionsRead

`OnSectionsRead(EntryId: Name, SectionIds: Array<Name>)` · Event Dispatcher

**Условие отправки.** Только реально показанные части.

**Получатель.** WBP_VT_Root → контроллер → Session. TryMarkBookRead для реально показанных разделов.

### WBP_VT_Book.OnCloseRequested

`OnCloseRequested()` · Event Dispatcher

**Условие отправки.** Вернуться к предыдущему экрану.

**Получатель.** WBP_VT_Root → [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]. CloseOverlay; восстановить контекст.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/WBP_VT_Notification|WBP_VT_Notification]].
