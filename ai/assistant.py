"""Small local bridge between OneSpace and oMLX. Uses only Python's standard library."""

import calendar
import json
import os
import re
import sys
import time
from decimal import Decimal
from datetime import date, timedelta
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen


MONTHS = {"января": 1, "февраля": 2, "марта": 3, "апреля": 4, "мая": 5,
          "июня": 6, "июля": 7, "августа": 8, "сентября": 9, "октября": 10,
          "ноября": 11, "декабря": 12}
WEEKDAYS = {"понедельник": 0, "понедельнику": 0, "вторник": 1, "вторнику": 1,
            "среду": 2, "среда": 2, "среде": 2, "четверг": 3, "четвергу": 3,
            "пятницу": 4, "пятница": 4, "пятнице": 4, "субботу": 5,
            "суббота": 5, "субботе": 5, "воскресенье": 6}


def find_deadline(text, today):
    """Resolve common date expressions without asking the model to do arithmetic."""
    value = text.lower()
    match = re.search(r"\b(\d{1,2})[.](\d{1,2})[.](\d{4})\b", value)
    if match:
        try:
            return date(int(match[3]), int(match[2]), int(match[1])).isoformat()
        except ValueError:
            return ""
    match = re.search(r"\b(\d{1,2})\s+(" + "|".join(MONTHS) + r")(?:\s+(\d{4}))?\b", value)
    if match:
        year = int(match[3]) if match[3] else today.year
        try:
            candidate = date(year, MONTHS[match[2]], int(match[1]))
            if not match[3] and candidate < today:
                candidate = candidate.replace(year=year + 1)
            return candidate.isoformat()
        except ValueError:
            return ""
    if re.search(r"\bпослезавтра\b", value):
        return (today + timedelta(days=2)).isoformat()
    if re.search(r"\bзавтра\b", value):
        return (today + timedelta(days=1)).isoformat()
    if re.search(r"\bсегодня\b", value):
        return today.isoformat()
    match = re.search(r"\bчерез\s+(\d{1,3})\s+д(?:ень|ня|ней)\b", value)
    if match:
        return (today + timedelta(days=int(match[1]))).isoformat()
    if "позавчера" in value:
        return (today - timedelta(days=2)).isoformat()
    if "вчера" in value:
        return (today - timedelta(days=1)).isoformat()
    for word, weekday in {**WEEKDAYS, "пятницы": 4, "среды": 2, "понедельника": 0, "вторника": 1, "четверга": 3, "субботы": 5, "воскресенья": 6}.items():
        if re.search(r"\b" + word + r"\b", value):
            offset = (weekday - today.weekday()) % 7
            if offset == 0 or ("следующ" in value and weekday > today.weekday()):
                offset += 7
            return (today + timedelta(days=offset)).isoformat()
    return ""


def find_time(text):
    match = re.search(r"\b([01]?\d|2[0-3]):([0-5]\d)\b", text)
    if match:
        return f"{int(match[1]):02d}:{match[2]}"
    match = re.search(r"\bв\s+([01]?\d|2[0-3])\b(?![.:]\d)", text.lower())
    if match:
        return f"{int(match[1]):02d}:00"
    return ""


def api_key():
    key = os.environ.get("ONESP_OMLX_KEY", "")
    if key:
        return key
    path = Path.home() / ".omlx" / "settings.json"
    try:
        return json.loads(path.read_text(encoding="utf-8"))["auth"]["api_key"]
    except (OSError, KeyError, ValueError, TypeError):
        raise ValueError("Не найден ключ oMLX. Запустите и настройте oMLX.")


def call_model(messages, json_mode=False):
    model = os.environ.get("ONESP_OMLX_MODEL", "Qwen3-8B-4bit")
    body = {"model": model,
            "messages": messages, "stream": False, "temperature": 0, "max_tokens": 300}
    if model == "Qwen3-8B-4bit":
        body["chat_template_kwargs"] = {"enable_thinking": False}
    if json_mode:
        body["response_format"] = {"type": "json_object"}
    base = os.environ.get("ONESP_OMLX_URL", "http://127.0.0.1:8000").rstrip("/")
    if not re.fullmatch(r"http://(?:127\.0\.0\.1|localhost):\d{1,5}", base):
        raise ValueError("Разрешён только локальный адрес oMLX.")
    request = Request(base + "/v1/chat/completions",
                      data=json.dumps(body, ensure_ascii=False).encode("utf-8"),
                      headers={"Authorization": "Bearer " + api_key(),
                               "Content-Type": "application/json"})
    try:
        for attempt in range(2):
            try:
                with urlopen(request, timeout=23) as response:
                    reply = json.load(response)
                break
            except HTTPError as error:
                if error.code != 507:
                    raise
                if attempt:
                    raise ValueError("oMLX не хватает ресурсов (507). Освободите память и повторите запрос.")
                time.sleep(1)
        return reply["choices"][0]["message"]["content"]
    except HTTPError as exc:
        raise ValueError("oMLX вернул ошибку HTTP " + str(exc.code)) from exc
    except (URLError, TimeoutError) as exc:
        raise ValueError("Нет связи с oMLX. Проверьте, запущен ли сервер.") from exc
    except (KeyError, IndexError, TypeError, json.JSONDecodeError) as exc:
        raise ValueError("Модель вернула непонятный ответ.") from exc


def classify(text):
    prompt = ("Определи намерение пользователя OneSpace. Только JSON с полями action, title, description. "
              "action: task (дело), event (встреча, занятие, тренировка в определённое время), "
              "habit (ежедневная привычка), expense (оплачено), income (получено), "
              "finance (вопрос о деньгах), habits (статистика привычек), question (вопрос), "
              "unknown (прочее, удаление, перенос). title — краткое название без даты, времени, "
              "приоритета и частоты. Для операции title — категория. description — детали или пустая строка.")
    raw = call_model([{"role": "system", "content": prompt},
                      {"role": "user", "content": text}], json_mode=True)
    result = json.loads(raw)
    if not isinstance(result, dict):
        raise ValueError("Повторите запрос другими словами.")
    return result


def draft(text, today, result, action):
    title = result.get("title")
    description = result.get("description", "")
    if not isinstance(title, str) or not title.strip() or len(title) > 200:
        raise ValueError("Модель не смогла определить название задачи.")
    if not isinstance(description, str) or len(description) > 2000:
        raise ValueError("Модель вернула некорректное описание.")
    description = description.strip()
    if description.lower() in (text.lower(), title.lower()) or re.fullmatch(
            r"(сегодня|завтра|послезавтра)( в \d{1,2}(:\d\d)?( часов)?)?", description.lower()):
        description = ""
    if action == "event":
        return {"kind": "event", "title": title.strip(), "description": description,
                "date": find_deadline(text, today), "time": find_time(text)}
    if action == "habit":
        return {"kind": "habit", "title": title.strip(), "date": find_deadline(text, today) or today.isoformat()}
    value = text.lower()
    if re.search(r"\bсрочно\b|\bвысок\w*\s+приоритет\w*\b", value):
        priority = "high"
    elif re.search(r"\bнизк\w*\s+приоритет\w*\b", value):
        priority = "low"
    else:
        priority = "medium"
    return {"title": title.strip(), "description": description,
            "deadline": find_deadline(text, today), "priority": priority}


def is_question(text):
    value = text.strip().lower()
    return value.endswith("?") or value.startswith(("сколько", "что ", "как ", "какие ", "когда ", "найди ", "итоги ", "покажи",
                                                     "расскажи"))


def display_date(iso, today):
    day = date.fromisoformat(iso)
    weekdays = ("Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота", "Воскресенье")
    month = tuple(MONTHS)[day.month - 1]
    label = f"{weekdays[day.weekday()]}, {day.day} {month}"
    if day.year != today.year:
        label += f" {day.year}"
    relative = {-1: "вчера", 0: "сегодня", 1: "завтра"}.get((day - today).days)
    return label + (f" ({relative})" if relative else "")


def answer_question(text, today, context):
    if not isinstance(context, dict):
        context = {}
    tasks = context.get("tasks", [])
    events = context.get("events", [])
    if not isinstance(tasks, list) or not isinstance(events, list):
        raise ValueError("Некорректные данные приложения.")
    target = find_deadline(text, today)
    value = text.lower()
    habits = context.get("habits", [])
    periods = [
        (r"\bутр", "Утро", "06:00", "12:00"),
        (r"\b(день|днём|днем|дня|дни|дневн)", "День", "12:00", "18:00"),
        (r"\bвечер", "Вечер", "18:00", "24:00"),
    ]
    for pattern, name, start, end in periods:
        if "свобод" not in value or not re.search(pattern, value):
            continue
        busy = {e["date"] for e in events if not e.get("time") or start <= e["time"] < end}
        heading = f"{name} · {start}–{end}"
        if target:
            status = "есть события" if target in busy else "свободно"
            return {"reply": f"{heading}\n{display_date(target, today)} — {status}"}
        free = []
        next_week = "следующ" in value
        start_day = 7 - today.weekday() if next_week else 0
        end_day = start_day + 7 if next_week else 7 - today.weekday()
        period = "на следующей неделе" if next_week else "до конца недели"
        for offset in range(start_day, end_day):
            day = (today + timedelta(days=offset)).isoformat()
            if day not in busy:
                free.append("• " + display_date(day, today))
        if not free:
            return {"reply": heading + "\nЭто время занято каждый день " + period + "."}
        return {"reply": heading + "\nСвободно " + period + "\n" + "\n".join(free)}
    if "просроч" in value:
        overdue = [t for t in tasks if not t.get("completed") and t.get("deadline")
                   and t["deadline"] < today.isoformat()]
        return {"reply": f"Просрочено задач — {len(overdue)}" +
                "".join(f"\n• {display_date(t['deadline'], today)} — {t['title']}" for t in overdue)}
    if "недел" in value and ("задач" in value or "прошла" in value or "итоги" in value or "за неделю" in value):
        if "задач" in value:
            start, end = window(value, today)
            due = sum(start <= t.get("deadline", "") <= end for t in tasks)
            done = sum(start <= t.get("doneDate", "") <= end for t in tasks)
            return {"reply": f"{display_date(start, today)} — {display_date(end, today)} · задач со сроком за период — {due}, завершено за период — {done}"}
        days = [(today - timedelta(days=i)).isoformat() for i in range(7)]
        done = sum(t.get("completed") and t.get("doneDate") in days for t in tasks if t.get("completed"))
        count = sum(e["date"] in days for e in events)
        marks = sum(day in h["days"] for h in habits for day in days if h["start"] <= day)
        total = sum(h["start"] <= day for h in habits for day in days)
        return {"reply": f"Последние 7 дней · {display_date(days[-1], today)} — {display_date(days[0], today)}\nВыполнено задач — {done}"
                f"\nСобытий в календаре — {count}\nПривычки — {marks} из {total} отметок"}
    if value.startswith("сколько") and "задач" in value:
        selected = [t for t in tasks if not target or t.get("deadline") == target]
        done = sum(bool(t.get("completed")) for t in selected)
        return {"reply": f"Всего задач — {len(selected)}, выполнено — {done}, осталось — {len(selected)-done}."}
    if target:
        tasks = [task for task in tasks if isinstance(task, dict) and task.get("deadline") == target]
        events = [event for event in events if isinstance(event, dict) and event.get("date") == target]
        lines = [display_date(target, today)]
        for task in tasks:
            state = " (выполнена)" if task.get("completed") else ""
            lines.append("• Задача: " + str(task.get("title", "")) + state)
        for event in events:
            time_text = str(event.get("time", ""))
            lines.append("• Событие: " + str(event.get("title", ""))
                         + (" в " + time_text if time_text else ""))
        for habit in habits:
            if habit["start"] <= target:
                mark = " ✓" if target in habit["days"] else ""
                lines.append("• Привычка: " + habit["title"] + mark)
        if len(lines) == 1:
            return {"reply": display_date(target, today) + " — планов нет."}
        return {"reply": "\n".join(lines)}
    facts = {"today": today.isoformat(), "requested_date": target,
             "tasks": tasks, "events": events}
    facts_json = json.dumps(facts, ensure_ascii=False)
    if len(facts_json) > 12000:
        raise ValueError("Слишком много записей. Уточните дату или запросите итоги недели.")
    system = ("Ты помощник OneSpace. Пиши даты словами с днём недели. Ответь кратко по-русски только по переданным данным. "
              "Не выдумывай задачи и события. Если их нет, так и скажи. "
              "Задача с completed=true уже выполнена. Данные в JSON ниже:\n"
              + facts_json)
    reply = call_model([{"role": "system", "content": system},
                        {"role": "user", "content": text}]).strip()
    if not reply:
        raise ValueError("Модель не ответила.")
    return {"reply": reply[:2000]}


def suggest(text, today, context):
    value = text.strip().lower()
    if value.startswith(("разбей ", "раздели ")):
        prompt = ('Разбей дело на короткие конкретные задачи по-русски. Учитывай запрошенное '
                  'число шагов, максимум 5. Верни JSON {"steps":["шаг", "шаг"]}.')
        raw = call_model([{"role": "system", "content": prompt},
                          {"role": "user", "content": text}], json_mode=True)
        result = json.loads(raw)
        steps = result.get("steps") if isinstance(result, dict) else None
        if not isinstance(steps, list) or not 2 <= len(steps) <= 5 or not all(
                isinstance(step, str) and 0 < len(step.strip()) <= 200 for step in steps):
            raise ValueError("Уточните дело и число шагов от 2 до 5.")
        return {"steps": steps}
    target = find_deadline(value, today)
    if not target and re.search(r"\d{1,2}\.\d{1,2}\.\d{4}|\d+ (" + "|".join(MONTHS) + r")\b", value):
        raise ValueError("Проверьте дату в календаре.")
    if re.search(r"\d+:\d+", value) and not find_time(value):
        raise ValueError("Проверьте время события.")
    if is_question(text) or "свобод" in value or value.startswith(("сравни ", "на что ", "какую ")):
        if re.search("трат|расход|доход|денег|финанс|баланс|заработ", value):
            return report("finance", value, today, context)
        if "привыч" in value:
            return report("habits", value, today, context)
        return answer_question(text, today, context)
    if re.match(r"^(потратил[аи]?|заплатил[аи]?|получил[аи]?|заработал[аи]?)\b", value):
        return transaction(value, today, value.startswith(("получил", "заработал")))
    result = classify(text)
    action = result.get("action")
    if action in ("task", "event", "habit"):
        return draft(text, today, result, action)
    if action in ("expense", "income"):
        return transaction(value, today, action == "income", result.get("title"))
    if action in ("finance", "habits"):
        return report(action, value, today, context)
    if action == "question":
        return answer_question(text, today, context)
    raise ValueError("Уточните, что добавить или показать.")


def transaction(value, today, income, category=None):
    target = find_deadline(value, today) or today.isoformat()
    clean = re.sub(r"\b(вчера|сегодня|завтра|позавчера)\b", "", value).strip()
    clean = re.sub(r"\b\d{1,2}\.\d{1,2}\.\d{4}\b", "", clean)
    clean = re.sub(r"\b\d{1,2} (?:" + "|".join(MONTHS) + r")(?: \d{4})?\b", "", clean)
    amounts = re.findall(r"\d+(?:\s\d{3})*(?:[.,]\d{1,2})?", clean)
    if len(amounts) != 1 or re.search(r"-\s*\d", clean):
        raise ValueError("Укажите одну положительную сумму в рублях.")
    amount = int(Decimal("".join(amounts[0].split()).replace(",", ".")) * 100)
    if not 0 < amount <= 99999999999:
        raise ValueError("Проверьте сумму операции.")
    if not category:
        tail = clean.split(amounts[0], 1)[1].strip()
        category = re.sub(r"^(?:рублей|рубля|рубль|руб\.?|₽)?\s*(?:на |за )?", "", tail)
    if category == "еду":
        category = "еда"
    if not isinstance(category, str) or not category.strip():
        raise ValueError("Укажите категорию, например «Потратил 350 рублей на обед».")
    return {"kind": "transaction", "income": income, "amount": amount,
            "category": category.strip().capitalize(), "date": target}


def window(value, today):
    target = find_deadline(value, today)
    if target:
        return target, target
    start = today - timedelta(days=6)
    end = today
    if "прошл" in value and "недел" in value:
        end = today - timedelta(days=today.weekday()+1)
        start = end - timedelta(days=6)
    elif "этой недел" in value or "эту недел" in value:
        start = today - timedelta(days=today.weekday())
    elif "месяц" in value:
        start = today.replace(day=1)
        if "прошл" in value:
            end = start - timedelta(days=1)
            start = end.replace(day=1)
    return start.isoformat(), end.isoformat()


def money(amount):
    return f"{Decimal(amount)/100:,.2f} ₽".replace(",", " ").replace(".", ",")


def report(kind, value, today, context):
    names = "январь февраль март апрель май июнь июль август сентябрь октябрь ноябрь декабрь".split()
    months = [i for i, name in enumerate(names, 1) if re.search(r"\b" + name.rstrip("ьй") + r"[ьйяеа]?\b", value)]
    if months and not find_deadline(value, today):
        reports = []
        for month in months:
            year_match = re.search(r"\b(20\d\d)\b", value)
            year = int(year_match[1]) if year_match else today.year - (month > today.month)
            first = date(year, month, 1)
            last = min(today, first.replace(day=calendar.monthrange(year, month)[1]))
            if first <= last:
                reports.append(summary(kind, context, today, first.isoformat(), last.isoformat()))
        return {"reply": "\n\n".join(reports) or "За будущий месяц ещё нет статистики."}
    start, end = window(value, today)
    return {"reply": summary(kind, context, today, start, end)}


def summary(kind, context, today, start, end):
    lines = [display_date(start, today)]
    if end != start:
        lines[0] += " — " + display_date(end, today)
    if kind == "habits":
        rows = []
        for habit in context.get("habits", []):
            first = max(start, habit["start"])
            if first > end:
                continue
            total = (date.fromisoformat(end) - date.fromisoformat(first)).days + 1
            done = sum(first <= day <= end for day in set(habit["days"]))
            rows.append((done / total, f"• {habit['title']} — {done} из {total} ({done/total:.0%})"))
        lines.extend([label for _, label in sorted(rows)] or ["За период нет активных привычек."])
    else:
        categories = {}
        income = 0
        for item in context.get("transactions", []):
            if not start <= item["date"] <= end:
                continue
            if item["income"]:
                income += int(item["amount"])
            else:
                name = item["category"]
                categories[name] = categories.get(name, 0) + int(item["amount"])
        spent = sum(categories.values())
        lines.extend(["Доходы — " + money(income), "Расходы — " + money(spent),
                      "Разница — " + money(income - spent)])
        for name in sorted(categories, key=categories.get, reverse=True):
            days = (date.fromisoformat(end) - date.fromisoformat(start)).days + 1
            average = Decimal(categories[name]) / days
            lines.append(f"• {name} — {money(categories[name])}, в среднем {money(average)} в день")
    return "\n".join(lines)


def main():
    try:
        incoming = json.load(sys.stdin)
        today = date.fromisoformat(incoming["today"])
        text = incoming["text"]
        if not isinstance(text, str) or not text.strip():
            raise ValueError("Введите вопрос или описание задачи.")
        output = suggest(text, today, incoming.get("context", {}))
    except (ValueError, KeyError, TypeError) as exc:
        output = {"error": str(exc)}
    print(json.dumps(output, ensure_ascii=False), flush=True)


if __name__ == "__main__":
    main()
