---
in_progress: false
doc_type: "Карточка класса"
section: "Технический справочник"
tags:
  - vaatlei
  - doc/class
  - system/treatment
  - system/ui
---

# WBP_VT_ExperimentFeedback

Показывает последствия уже принятого опыта и сообщает о завершении показа.

## Сценарий работы

[[03 Игровые системы#Core — исследование и лечение пациента|Core]] · Наблюдаемая реакция помогает решить, стоит ли продолжать лечение.

После принятого опыта контроллер подготавливает Feedback, а Root открывает это окно. Render показывает видимые изменения и реакцию пациента из уже рассчитанного результата.

Кнопка «Продолжить» вызывает RequestClose и отправляет OnFeedbackClosed с RequestId и RunId. Root сверяет их с текущим показом и завершает блокировку. Повторный Render того же результата не должен заново открывать окно или применять лечение.

## Создание и место в проекте

| Свойство | Контракт |
| --- | --- |
| Родитель | `UserWidget` |
| План размещения ассета | `Content/VT/UI/Widgets/WBP_VT_ExperimentFeedback.uasset` |
| Кто создаёт и хранит объект | Создаёт и хранит Root через FeedbackWidget; не элемент ScreenWidgets. |
| Жизненный цикл | Создаёт Root один раз; скрывает между результатами; повторный Render одного RequestId не открывает окно заново. |
| Раздел | [[Разделы/09. Ввод, сцена и интерфейс\|Ввод, сцена и интерфейс]] |

## Собственные поля

### WBP_VT_ExperimentFeedback.Feedback

[[Справочники/Структуры данных#ST_VT_ExperimentFeedbackView|ST_VT_ExperimentFeedbackView]] — Последний показанный результат.

## Методы и функции

### WBP_VT_ExperimentFeedback.Render

`Feedback: ST_VT_ExperimentFeedbackView → void` · Public по проекту

Показать до/после, реакцию и безопасные доступные действия. Render не отправляет игровые команды.

**Вызов.** [[Классы/WBP_VT_Root|WBP_VT_Root]] / PlayerController.

### WBP_VT_ExperimentFeedback.RequestClose

`() → void` · Custom Event

Custom Event от кнопки Продолжить; отправить OnFeedbackClosed.

**Вызов.** Обработчик кнопки «Продолжить» у этого виджета.

## Делегаты и подписчики

### WBP_VT_ExperimentFeedback.OnFeedbackClosed

`OnFeedbackClosed(RequestId: Guid, RunId: Guid)` · Event Dispatcher

**Условие отправки.** Ручное завершение показа; не повторное применение лечения.

**Получатель.** [[Классы/WBP_VT_Root#WBP_VT_Root.CompleteFeedback|WBP_VT_Root.CompleteFeedback]]. Проверить RequestId/RunId; снять блокировку показа без повторного лечения.

## Связанные карточки

[[Классы/WBP_VT_Root|WBP_VT_Root]], [[Классы/BP_VT_PlayerController|BP_VT_PlayerController]], [[Классы/BFL_VT_Presentation|BFL_VT_Presentation]].
