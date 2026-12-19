---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_Pause

Открывает настройки и позволяет продолжить, перезапустить или завершить прохождение.

## Сценарий работы

Пауза открывается поверх текущего контекста. OnResumeRequested закрывает её и возвращает прежний допустимый экран; OnSettingsChanged передаёт изменения настроек через контроллер в GameInstance.

Начало заново и выход используют OnRestartRequested и OnExitRequested с предусмотренными подтверждениями. Новое прохождение сбрасывает старое состояние; продолжение из паузы возвращает к текущему работающему запуску.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Pause.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_Pause.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_Pause.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_Pause.OnResumeRequested

`OnResumeRequested()` · Event Dispatcher

**Условие отправки.** Закрыть оверлей.

**Получатель.** WBP_VT_Root → [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]. CloseOverlay; продолжить работающий запуск.

### WBP_VT_Pause.OnSettingsChanged

`OnSettingsChanged(Settings: ST_VT_Settings)` · Event Dispatcher

**Условие отправки.** Изменённые настройки.

**Получатель.** WBP_VT_Root → контроллер → GameInstance. ApplySettings; не изменять RunState.

### WBP_VT_Pause.OnExitRequested

`OnExitRequested()` · Event Dispatcher

**Условие отправки.** Выход с предупреждением о сбросе текущего прохождения.

**Получатель.** WBP_VT_Root → BP_VT_PlayerController. Подтверждение → ReturnToMainMenu либо Quit Game; записи прохождения нет.

### WBP_VT_Pause.OnRestartRequested

`OnRestartRequested()` · Event Dispatcher

**Условие отправки.** После подтверждения создать новое прохождение.

**Получатель.** WBP_VT_Root → контроллер → GameInstance. Подтверждение → StartNewGame; сбросить представление.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_GameInstance|BP_VT_GameInstance]], [[Классы/BP_VT_SettingsSaveGame|BP_VT_SettingsSaveGame]].
