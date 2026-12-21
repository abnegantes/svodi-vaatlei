---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/alchemy
---

# WBP_VT_Athanor

**Рабочая сборка 1.5.** Экран рисует `UVTWorkshopRoot::PaintAthanor` в `VTAthanor.cpp`. Вход через «Лечить» и выход обслуживают `ALavkaEye` и `UVTRunSession`. Отдельный Blueprint Атанора пока не создаётся. Ниже описана целевая архитектура смешивания.

Показывает состав и цель опыта и передаёт контроллеру выбранный игроком режим огня.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] · Подготовка состава и исполнение выбранного опыта.

Игрок выбирает цель, вещества и направление переноса. OnDraftChanged передаёт подготовку через Root и контроллер в Session.TrySetDraft; подготовка может оставаться неполной.

Нажатие одной из трёх кнопок огня отправляет OnExperimentRequested(Fire) и сразу вызывает SubmitExperiment без дополнительного подтверждения. Заземление передаётся через OnGroundRequested. Получив новую проекцию, Render обновляет экран и не запускает повторный опыт.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_Athanor.uasset` |
| Кто создаёт и хранит объект | Создаёт и удерживает [[Классы/WBP_VT_Root\|WBP_VT_Root]] в ScreenWidgets; родитель по наследованию UserWidget. |
| Жизненный цикл | Создаёт WBP_VT_Root. Делегаты команд связывает PC/Root один раз; при удалении отвязать. Наследование от UserWidget, не от Root. |
| Раздел | [[Разделы/05. Система приготовления смесей и проб\|Система приготовления смесей и проб]] |

## Собственные поля

### WBP_VT_Athanor.View

[[Справочники/Структуры данных#ST_VT_PlayerView|ST_VT_PlayerView]] — Проекция для отображения.

## Методы и функции

### WBP_VT_Athanor.Render

`NewView: ST_VT_PlayerView → void` · Public по проекту

Заполнить текст/состояние кнопок; не вызывать игровые команды.

**Вызов.** WBP_VT_Root / PlayerController.

## Делегаты и подписчики

### WBP_VT_Athanor.OnDraftChanged

`OnDraftChanged(Draft: ST_VT_ExperimentDraft)` · Event Dispatcher

**Условие отправки.** Игрок изменил подготовку опыта на экране атанора.

**Получатель.** WBP_VT_Root → контроллер → Session. TrySetDraft; неполная подготовка допустима.

### WBP_VT_Athanor.OnExperimentRequested

`OnExperimentRequested(Fire: E_VT_FireLevel)` · Event Dispatcher

**Условие отправки.** Нажатие конкретной кнопки сразу запускает опыт; отдельного подтверждения нет.

**Получатель.** WBP_VT_Root → [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]]. SubmitExperiment(Fire); нажатая кнопка задаёт режим и сразу запускает.

### WBP_VT_Athanor.OnGroundRequested

`OnGroundRequested()` · Event Dispatcher

**Условие отправки.** Заземление.

**Получатель.** WBP_VT_Root → контроллер → Session. TryGround; при Grace=0 применение тоже расходуется.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BP_VT_GameSession|BP_VT_GameSession]], [[Классы/BP_VT_Athanor|BP_VT_Athanor]].
