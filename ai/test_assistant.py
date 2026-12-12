import unittest
from datetime import date
from unittest.mock import patch

from assistant import answer_question, find_deadline, find_time, is_question, suggest


class DeadlineTests(unittest.TestCase):
    def setUp(self):
        self.today = date(2026, 12, 7)

    def test_relative_dates(self):
        self.assertEqual(find_deadline("сделать завтра", self.today), "2026-12-08")
        self.assertEqual(find_deadline("купить через 3 дня", self.today), "2026-12-10")
        self.assertEqual(find_deadline("отчёт к пятнице", self.today), "2026-12-11")

    def test_explicit_and_invalid_dates(self):
        self.assertEqual(find_deadline("до 15 декабря", self.today), "2026-12-15")
        self.assertEqual(find_deadline("до 10.12.2026", self.today), "2026-12-10")
        self.assertEqual(find_deadline("до 31.02.2026", self.today), "")

    def test_no_date(self):
        self.assertEqual(find_deadline("купить подарок", self.today), "")

    def test_daily_plan_includes_every_item(self):
        context = {"tasks": [{"title": "Доклад", "deadline": "2026-12-08",
                              "completed": False}],
                   "events": [{"title": "Встреча", "date": "2026-12-08", "time": "15:00"}]}
        self.assertTrue(is_question("Что у меня завтра?"))
        reply = answer_question("Что у меня завтра?", self.today, context)["reply"]
        self.assertIn("Доклад", reply)
        self.assertIn("Встреча", reply)

    def test_priority_and_date_come_from_user_text(self):
        with patch("assistant.call_model", return_value='{"action":"task","title":"Купить молоко","description":"Завтра","priority":"high"}'):
            task = suggest("Купить молоко завтра", self.today, {})
        self.assertEqual(task["deadline"], "2026-12-08")
        self.assertEqual(task["priority"], "medium")
        self.assertEqual(task["description"], "")

    def test_event_with_date_and_time(self):
        text = "Назначь встречу с Миланой завтра в 15:30"
        self.assertEqual(find_time(text), "15:30")
        with patch("assistant.call_model", return_value='{"action":"event","title":"Встреча с Миланой","description":""}'):
            event = suggest(text, self.today, {})
        self.assertEqual(event["kind"], "event")
        self.assertEqual(event["date"], "2026-12-08")
        self.assertEqual(event["time"], "15:30")


    def test_money_and_dates(self):
        item = suggest("Потратил 1 500,50 на еду вчера", self.today, {})
        self.assertEqual((item["amount"], item["date"], item["category"]), (150050, "2026-12-06", "Еда"))
        with self.assertRaises(ValueError):
            suggest("Потратил 350 рублей", self.today, {})
        with self.assertRaises(ValueError):
            suggest("Встреча 31 февраля", self.today, {})

    def test_months(self):
        data = {"transactions": [{"date": "2026-11-10", "amount": "12500", "income": False, "category": "Еда"},
                                 {"date": "2026-12-01", "amount": "25001", "income": False, "category": "Еда"}]}
        reply = suggest("Сравни расходы за ноябрь и декабрь", self.today, data)["reply"]
        self.assertIn("Расходы — 125,00", reply)
        self.assertIn("Расходы — 250,01", reply)

    def test_habit_start_and_week(self):
        data = {"habits": [{"start": "2026-12-06", "days": ["2026-12-07"], "title": "Чтение"}]}
        self.assertIn("1 из 2", suggest("Как с привычками за неделю?", self.today, data)["reply"])
        reply = suggest("Найди свободное утро на следующей неделе", self.today, {})["reply"]
        self.assertIn("14 декабря", reply)
        self.assertNotIn("Понедельник, 7 декабря", reply)
        self.assertEqual(find_time("Встреча завтра в 9"), "09:00")


if __name__ == "__main__":
    unittest.main()
