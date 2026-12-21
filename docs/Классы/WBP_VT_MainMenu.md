---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/ui
---

# WBP_VT_MainMenu

**В рабочей лавке.** Родитель VTMainMenu управляет видео, разделом «Об игре» и вступлением. ConfirmChoice(1) показывает раздел. SelectAboutTab меняет вкладку, BackToMenu возвращает к меню. HandleAboutKey обрабатывает клавиатуру. FVTBackButton выбирает оформление общей кнопки. Root хранит виджет в MainMenu и передаёт событие OnNewGameRequested контроллеру. Три сцены идут по шесть секунд. Длительностью и началом затемнения управляет PageSeconds в VTMainMenu.cpp. Через 18 секунд контроллер создаёт прохождение в UVTRunSession и показывает первое видение.

## Контракт полного демо

Показывает главное меню, открывает «Об игре» и принимает запрос на начало прохождения.

## Сценарий работы

Root показывает главное меню и передаёт сведения в Render. Когда игрок нажимает начало новой игры, виджет отправляет OnNewGameRequested; дальнейшее действие проходит через Root и контроллер к GameInstance.

При активном прохождении сброс требует предусмотренного подтверждения. Render только обновляет тексты и кнопки. Продолжения сохранённого прохождения в демо нет.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `VTMainMenu` → `UserWidget` |
| Ассет в проекте | `Content/VT/UI/Widgets/WBP_VT_MainMenu.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_MainMenu.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_MainMenu.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_MainMenu.OnNewGameRequested

`OnNewGameRequested()` · Event Dispatcher

**Условие отправки.** Начать новое прохождение; подтверждение сброса при активной игре.

**Получатель.** WBP_VT_Root → контроллер → GameInstance. Подтверждённый новый старт → StartNewGame.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_GameInstance|BP_VT_GameInstance]].
