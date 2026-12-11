"""End-to-end tests; all databases and backups live in temporary directories."""
import ctypes as C
from datetime import date
import os
import re
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

EXE = str(Path(sys.argv.pop(1)).resolve())
PHONE = '13800138000'


def legacy_fixture():
    """The exact v0.1 C layout, independent of the upgraded structures."""
    class Customer(C.Structure):
        _fields_ = [('id', C.c_int), ('active', C.c_int), ('balance', C.c_int),
                    ('name', C.c_char * 64), ('phone', C.c_char * 64), ('password', C.c_char * 64)]
    class Option(C.Structure):
        _fields_ = [('id', C.c_int), ('active', C.c_int), ('kind', C.c_int),
                    ('price', C.c_int), ('name', C.c_char * 64)]
    class Order(C.Structure):
        _fields_ = [('id', C.c_int), ('customer_id', C.c_int), ('quantity', C.c_int),
                    ('unit_price', C.c_int), ('total', C.c_int), ('ids', C.c_int * 3),
                    ('choices', (C.c_char * 64) * 3), ('created', C.c_char * 64)]
    class DB(C.Structure):
        _fields_ = [('version', C.c_uint), ('customer_count', C.c_int),
                    ('option_count', C.c_int), ('order_count', C.c_int),
                    ('customers', Customer * 100), ('options', Option * 64), ('orders', Order * 1000)]
    db = DB()
    db.version, db.customer_count, db.option_count, db.order_count = 1, 1, 3, 1
    c = db.customers[0]
    c.id, c.active, c.balance = 1001, 1, 5200
    c.name, c.phone, c.password = b'Alice', b'12345', b'secret'
    for i, (name, price) in enumerate([(b'Thin', 0), (b'10 inch', 2000), (b'Margherita', 400)]):
        o = db.options[i]
        o.id, o.active, o.kind, o.price, o.name = i + 1, 1, i + 1, price, name
    o = db.orders[0]
    o.id, o.customer_id, o.quantity, o.unit_price, o.total = 1, 1001, 2, 2400, 4800
    o.created = b'2026-11-23 12:00:00'
    for i in range(3):
        o.ids[i], o.choices[i].value = i + 1, db.options[i].name
    return b'PIZZADB1' + bytes(db)


class PizzaTests(unittest.TestCase):
    """Black-box CLI tests; each test gets its own temporary database."""

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.db = Path(self.temp.name) / 'pizza.db'

    def run_cli(self, lines, expected=0, database=None):
        """Run the executable with one input line per list item."""
        result = subprocess.run([EXE, str(database or self.db)],
                                input='\n'.join(map(str, lines)) + '\n',
                                text=True, capture_output=True, timeout=15,
                                env=dict(os.environ, PIZZA_MANAGER_PASSWORD='admin123'))
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
        return result.stdout + result.stderr

    def register(self):
        """Register the standard test customer Alice."""
        self.assertIn('Created account 1001', self.run_cli([1, 'Alice', PHONE, 'secret', 0]))

    def buy(self, deposit='100'):
        """Deposit and buy two 24.00 pizzas, returning the CLI output."""
        self.register()
        return self.run_cli([2, 1001, 'secret', 3, deposit, 1, 1, 3, 9, 2, 0, 1, 0, 0])

    def test_payment_summary_history_statistics_and_restart(self):
        out = self.buy()
        self.assertIn('ORDER SUMMARY', out)
        self.assertIn('Balance after payment: 52.00', out)
        self.assertLess(out.index('ORDER SUMMARY'), out.index('Confirm payment?'))
        self.assertIn('Order #1 paid', out)
        out = self.run_cli([2, 1001, 'secret', 2, 0, 3, 'admin123', 3, 1, 0, 0])
        self.assertIn('unit 24.00 | total 48.00', out)
        self.assertIn('Pending | order total', out)
        self.assertIn('Paid orders: 1', out)
        self.assertIn('Pizzas sold: 2', out)
        self.assertIn('Revenue: 48.00', out)

    def test_multi_item_checkout_is_one_order(self):
        self.register()
        out = self.run_cli([2, 1001, 'secret', 3, 100, 1,
                            1, 3, 9, 2, 1, 2, 4, 10, 1, 0, 1, 0, 0])
        self.assertIn('Total: 83.00', out)
        self.assertIn('Balance after payment: 17.00', out)
        out = self.run_cli([2, 1001, 'secret', 2, 0, 3, 'admin123', 3, 1, 0, 0])
        self.assertIn('Margherita | qty 2', out)
        self.assertIn('BBQ Chicken | qty 1', out)
        self.assertIn('Paid orders: 1', out)
        self.assertIn('Pizzas sold: 3', out)
        self.assertIn('Revenue: 83.00', out)
        self.assertIn('9 | Margherita | 2 pizzas', out)
        self.assertIn('10 | BBQ Chicken | 1 pizzas', out)

    def test_item_over_limit_keeps_previous_cart(self):
        # Two expensive components make a second item exceed MONEY_LIMIT.
        self.run_cli([3, 'admin123', 1, 2, 1, 'Thin and Crispy', '400000.00',
                      1, 2, 3, '10 inch', '400000.00', 0, 0])
        self.register()
        out = self.run_cli([2, 1001, 'secret', 3, '1000000.00',
                            1, 1, 3, 7, 1,
                            1, 1, 3, 7, 1,
                            1, 0, 0])
        self.assertIn('Order total exceeds supported limit.', out)
        self.assertIn('The new item was not added; your existing cart is kept.', out)
        self.assertIn('ORDER SUMMARY', out)
        self.assertIn('Total: 800008.00', out)
        self.assertIn('Order #1 paid', out)
        history = self.run_cli([2, 1001, 'secret', 2, 0, 0])
        self.assertIn('Thin and Crispy / 10 inch / Supreme | qty 1', history)
        self.assertNotIn('qty 2', history)
        self.assertEqual(history.count('order total'), 1)

    def test_remove_first_middle_last_and_only_item(self):
        self.register()
        # Four distinct toppings. Revisit the summary after every deletion.
        out = self.run_cli([2, 1001, 'secret', 3, 200, 1,
                            1, 3, 7, 1, 1, 1, 3, 8, 1, 1,
                            1, 3, 9, 1, 1, 1, 3, 10, 1, 0,
                            2, 2, 2, 1, 2, 2, 2, 1, 2, 0, 0])
        summaries = out.split('ORDER SUMMARY')[1:]
        for summary, totals in zip(summaries, ['106.00', '80.00', '52.00', '24.00']):
            self.assertIn('Total: ' + totals, summary)
        self.assertEqual(len(summaries), 4)
        self.assertIn('1. Thin and Crispy / 10 inch / Margherita', summaries[-1])
        self.assertIn('Cart is empty', out)
        self.assertIn('No orders yet', out)
        self.assertIn('Balance: 200.00', out)
        self.assertNotIn(' paid.', out)

    def test_remove_item_to_afford_order_and_confirm(self):
        self.register()
        out = self.run_cli([2, 1001, 'secret', 3, 62, 1,
                            1, 4, 8, 2, 1, 1, 3, 9, 1, 0, 2, 2, 1, 0, 0])
        self.assertIn('Insufficient balance', out)
        self.assertIn('Order #1 paid', out)
        history = self.run_cli([2, 1001, 'secret', 2, 0, 3, 'admin123', 3, 1, 0, 0])
        self.assertIn('Balance: 0.00', history)
        self.assertIn('Hawaiian | qty 2 | unit 31.00 | total 62.00', history)
        self.assertNotIn('Margherita | qty', history)
        self.assertIn('Paid orders: 1', history)
        self.assertIn('Revenue: 62.00', history)
        self.assertIn('8 | Hawaiian | 2 pizzas', history)

    def test_failed_payment_has_no_receipt_and_can_be_retried(self):
        self.register()
        self.run_cli([2, 1001, 'secret', 3, 100, 0, 0])
        original = self.db.read_bytes()
        blocked = Path(str(self.db) + '.bak.tmp')
        blocked.mkdir()
        pay = [2, 1001, 'secret', 1, 1, 3, 9, 2, 0, 1, 0, 0]
        out = self.run_cli(pay)
        self.assertIn('Change rolled back', out)
        self.assertNotIn(' paid.', out)
        self.assertNotIn('Balance after payment:', out)
        self.assertEqual(self.db.read_bytes(), original)
        history = self.run_cli([2, 1001, 'secret', 2, 0, 0])
        self.assertIn('Balance: 100.00', history)
        self.assertIn('No orders yet', history)
        blocked.rmdir()
        self.assertIn('Order #1 paid', self.run_cli(pay))
        self.assertIn('Balance: 52.00', self.run_cli([2, 1001, 'secret', 0, 0]))

    def test_history_is_private_and_retired_topping_keeps_sales(self):
        self.buy()
        self.run_cli([1, 'Bob', PHONE, 'other', 0])
        bob = self.run_cli([2, 1002, 'other', 2, 0, 0])
        self.assertIn('No orders yet', bob)
        self.assertNotIn('Margherita | qty', bob)
        sales = self.run_cli([3, 'admin123', 1, 2, 9, 'Classic Cheese', '12.00',
                              1, 3, 9, 1, 3, 1, 0, 0])
        self.assertIn('9 | Classic Cheese | 2 pizzas', sales)
        self.assertIn('Revenue: 48.00', sales)

    def test_insufficient_funds_and_bad_inputs(self):
        self.register()
        out = self.run_cli(['abc', 2, 1001, 'secret', 1, 3, 1, 3, 9, 1, 0,
                            3, '-1', 'nan', '1.001', '999999999999999999999', '10.25',
                            1, 0, 0, 0])
        self.assertIn('Wrong category', out)
        self.assertIn('Insufficient balance', out)
        self.assertIn('Balance: 10.25', out)
        self.assertNotIn('paid.', out)
        self.assertIn('No orders yet', self.run_cli([2, 1001, 'secret', 2, 0, 0]))

    def test_menu_edit_keeps_order_snapshot(self):
        self.buy()
        self.run_cli([3, 'admin123', 1, 2, 9, 'Classic Cheese', '12.00', 0, 0])
        out = self.run_cli([2, 1001, 'secret', 2, 0, 4, 0])
        self.assertIn('Margherita | qty 2 | unit 24.00', out)
        self.assertIn('Classic Cheese | 12.00', out)

    def test_manager_customer_and_menu_operations(self):
        out = self.run_cli([3, 'admin123', 2, 1, 'Bob', PHONE, 'pw',
                            2, 2, 1001, 'Robert', '+441234567890',
                            1, 1, 3, 'Vegetarian', '5.50',
                            1, 3, 11, 1, 2, 3, 1001, 1, 0, 0])
        self.assertIn('Profile updated', out)
        self.assertIn('Menu updated', out)
        self.assertIn('Option taken off sale', out)
        self.assertIn('Account removed', out)
        out = self.run_cli([2, 1001, 'pw', 1, 'New', PHONE, 'newpw', 0])
        self.assertIn('Invalid credentials', out)
        self.assertIn('Created account 1002', out)

    def test_off_sale_restore_and_last_option_protection(self):
        self.register()
        self.run_cli([3, 'admin123', 1, 3, 9, 1, 0, 0])
        out = self.run_cli([2, 1001, 'secret', 1, 1, 3, 9, '/back', 0, 0])
        self.assertIn('inactive option', out)
        self.run_cli([3, 'admin123', 1, 4, 9, 1, 0, 0])
        self.assertIn('9 | Margherita', self.run_cli([4, 0]))
        out = self.run_cli([3, 'admin123', 1, 3, 1, 1, 1, 3, 2, 0, 0])
        self.assertIn('Keep at least one option', out)

    def test_cancel_payment_and_authentication(self):
        self.register()
        out = self.run_cli([2, 1001, 'wrong', 3, 'wrong', 2, 1001, 'secret',
                            3, '100', 1, 1, 3, 9, 1, 0, 0, 2, 0, 0])
        self.assertEqual(out.count('Invalid credentials'), 2)
        self.assertIn('Balance: 100.00', out)
        self.assertIn('No orders yet', out)

    def test_phone_validation(self):
        out = self.run_cli([1, 'Alice', 'abc', '123', '+1234567890123456',
                            '+441234567890', 'secret', 0])
        self.assertEqual(out.count('Telephone must have'), 3)
        self.assertIn('Created account 1001', out)
        out = self.run_cli([2, 1001, 'secret', 4, 'Alice New', 'bad', PHONE, 0, 0])
        self.assertIn('Profile updated', out)

    def test_password_change_and_reauthentication(self):
        self.register()
        out = self.run_cli([2, 1001, 'secret', 5, 'wrong', 5, 'secret', 'new', 'different',
                            5, 'secret', 'newsecret', 'newsecret', 0,
                            2, 1001, 'secret', 2, 1001, 'newsecret', 0, 0])
        self.assertIn('Incorrect current password', out)
        self.assertIn('Passwords do not match', out)
        self.assertIn('Password changed', out)
        self.assertEqual(out.count('Invalid credentials'), 1)
        self.assertIn('Account 1001', out)

    def test_order_status_progression(self):
        self.buy()
        self.run_cli([3, 'admin123', 4, 1, 1, 0, 0])
        self.assertIn('Preparing | order total', self.run_cli([2, 1001, 'secret', 2, 0, 0]))
        self.run_cli([3, 'admin123', 4, 1, 1, 0, 0])
        out = self.run_cli([3, 'admin123', 4, 1, 3, 1, 0, 0])
        self.assertIn('already completed', out)
        self.assertIn('Revenue: 48.00', out)
        self.assertIn('Completed | order total', self.run_cli([2, 1001, 'secret', 2, 0, 0]))

    def test_date_range_and_calendar_validation(self):
        self.buy()
        today = date.today().isoformat()
        out = self.run_cli([3, 'admin123', 3, 2, '2025-02-29', today,
                            '0001-01-01', today, 0, 0])
        self.assertIn('real calendar date', out)
        self.assertIn('End date must be', out)
        self.assertIn('Revenue: 48.00', out)
        out = self.run_cli([3, 'admin123', 3, 2, '2000-02-29', '2000-02-29', 0, 0])
        self.assertIn('Paid orders: 0', out)
        self.assertIn('Revenue: 0.00', out)

    def test_registration_back_and_exit_at_every_field(self):
        for prefix in ([1], [1, 'Partial'], [1, 'Partial', PHONE]):
            for command in ('/back', '/exit'):
                with self.subTest(prefix=prefix, command=command):
                    out = self.run_cli([*prefix, command, 4, 0])
                    self.assertFalse(self.db.exists())
                    self.assertNotIn('Created account', out)
                    if command == '/back':
                        self.assertIn('10 inch', out)
                    else:
                        self.assertNotIn('Price per pizza', out)
                    self.assertIn('Goodbye.', out)

    def test_cancel_or_exit_all_interactive_operations_preserves_database(self):
        self.buy(deposit='1000')
        prefixes = [
            [2], [2, 1001], [3],
            [2, 1001, 'secret', 3],
            [2, 1001, 'secret', 4], [2, 1001, 'secret', 4, 'Changed'],
            [2, 1001, 'secret', 5], [2, 1001, 'secret', 5, 'secret'],
            [2, 1001, 'secret', 5, 'secret', 'new'],
            [3, 'admin123', 1], [3, 'admin123', 1, 1],
            [3, 'admin123', 1, 1, 3], [3, 'admin123', 1, 1, 3, 'New'],
            [3, 'admin123', 1, 2], [3, 'admin123', 1, 2, 9],
            [3, 'admin123', 1, 2, 9, 'Changed'],
            [3, 'admin123', 1, 3, 9],
            [3, 'admin123', 2], [3, 'admin123', 2, 2],
            [3, 'admin123', 2, 2, 1001], [3, 'admin123', 2, 2, 1001, 'Changed'],
            [3, 'admin123', 2, 1, 'Other', PHONE],
            [3, 'admin123', 3], [3, 'admin123', 3, 2],
            [3, 'admin123', 3, 2, '2026-01-01'],
            [3, 'admin123', 4], [3, 'admin123', 4, 1],
        ]
        cart = [2, 1001, 'secret', 1]
        # Every first-item input, add-another prompt, second-item input and checkout.
        prefixes += [cart + p for p in ([], [1], [1, 3], [1, 3, 9],
                     [1, 3, 9, 1], [1, 3, 9, 1, 0], [1, 3, 9, 1, 0, 2],
                     [1, 3, 9, 1, 1], [1, 3, 9, 1, 1, 2],
                     [1, 3, 9, 1, 1, 2, 4], [1, 3, 9, 1, 1, 2, 4, 10],
                     [1, 3, 9, 1, 1, 2, 4, 10, 1],
                     [1, 3, 9, 1, 1, 2, 4, 10, 1, 0])]
        original = self.db.read_bytes()
        backup = Path(str(self.db) + '.bak').read_bytes()
        for prefix in prefixes:
            for command in ('/back', '/exit'):
                with self.subTest(prefix=prefix, command=command):
                    out = self.run_cli(prefix + [command, '/exit'])
                    self.assertIn('Goodbye.', out)
                    self.assertEqual(self.db.read_bytes(), original)
                    self.assertEqual(Path(str(self.db) + '.bak').read_bytes(), backup)

    def test_restore_confirmation_and_customer_removal_can_cancel(self):
        self.register()
        self.run_cli([3, 'admin123', 1, 3, 9, 1, 0, 0])
        original = self.db.read_bytes()
        for prefix in ([3, 'admin123', 1, 4, 9], [3, 'admin123', 2, 3, 1001]):
            for command in ('/back', '/exit'):
                self.run_cli([*prefix, command, '/exit'])
                self.assertEqual(self.db.read_bytes(), original)

    def test_eof_does_not_create_partial_customer_or_payment(self):
        self.run_cli([1, 'Partial'])
        self.assertFalse(self.db.exists())
        self.register()
        self.run_cli([2, 1001, 'secret', 3, '100', 1, 1, 3, 9, 1, 0])
        out = self.run_cli([2, 1001, 'secret', 2, 0, 0])
        self.assertIn('Balance: 100.00', out)
        self.assertIn('No orders yet', out)

    def test_full_cart_checks_out_at_ten_items(self):
        self.register()
        lines = [2, 1001, 'secret', 3, 1000, 1]
        for i in range(10):
            lines += [1, 3, 9, 1]
            if i < 9:
                lines += [1]
        out = self.run_cli(lines + [1, 0, 0])
        self.assertIn('Cart is full', out)
        self.assertIn('Total: 240.00', out)
        self.assertIn('Balance after payment: 760.00', out)
        out = self.run_cli([3, 'admin123', 3, 1, 0, 0])
        self.assertIn('Paid orders: 1', out)
        self.assertIn('Pizzas sold: 10', out)

    def test_deleted_customer_keeps_sales_history(self):
        self.buy(deposit='48')
        self.run_cli([3, 'admin123', 2, 3, 1001, 1, 0, 0])
        out = self.run_cli([2, 1001, 'secret', 3, 'admin123', 3, 1, 0, 0])
        self.assertIn('Invalid credentials', out)
        self.assertIn('Paid orders: 1', out)
        self.assertIn('Revenue: 48.00', out)

    def test_backup_contains_previous_complete_snapshot(self):
        self.register()
        original = self.db.read_bytes()
        self.run_cli([2, 1001, 'secret', 3, 10, 0, 0])
        backup = Path(str(self.db) + '.bak')
        self.assertEqual(backup.read_bytes(), original)
        self.assertIn('Balance: 0.00', self.run_cli([2, 1001, 'secret', 0, 0], database=backup))
        self.assertIn('Balance: 10.00', self.run_cli([2, 1001, 'secret', 0, 0]))

    def test_registration_receipt_requires_saved_account(self):
        self.register()
        original = self.db.read_bytes()
        blocked = Path(str(self.db) + '.bak.tmp')
        blocked.mkdir()
        for entry in ([1], [3, 'admin123', 2, 1]):
            with self.subTest(entry=entry):
                out = self.run_cli([*entry, 'Bob', PHONE, 'demo', '/exit'])
                self.assertIn('Change rolled back', out)
                self.assertNotIn('Created account', out)
                self.assertEqual(original, self.db.read_bytes())
                login = self.run_cli([2, 1002, 'demo', 0])
                self.assertIn('Invalid credentials', login)
        blocked.rmdir()
        out = self.run_cli([3, 'admin123', 2, 1, 'Bob', PHONE, 'demo', 0, 0])
        self.assertLess(out.index('Changes saved.'), out.index('Created account 1002.'))
        self.assertIn('Account 1002 | Bob', self.run_cli([2, 1002, 'demo', 0, 0]))

    def test_password_receipt_requires_saved_password(self):
        self.register()
        original = self.db.read_bytes()
        blocked = Path(str(self.db) + '.bak.tmp')
        blocked.mkdir()
        change = [2, 1001, 'secret', 5, 'secret', 'newpass', 'newpass', 0, 0]
        out = self.run_cli(change)
        self.assertIn('Change rolled back', out)
        self.assertNotIn('Password changed.', out)
        self.assertEqual(original, self.db.read_bytes())
        self.assertIn('Invalid credentials', self.run_cli([2, 1001, 'newpass', 0]))
        self.assertIn('Account 1001 | Alice', self.run_cli([2, 1001, 'secret', 0, 0]))
        blocked.rmdir()
        out = self.run_cli(change)
        self.assertLess(out.index('Changes saved.'), out.index('Password changed.'))
        self.assertIn('Account 1001 | Alice', self.run_cli([2, 1001, 'newpass', 0, 0]))
        self.assertIn('Invalid credentials', self.run_cli([2, 1001, 'secret', 0]))

    def test_names_reject_whitespace_during_registration_and_edits(self):
        out = self.run_cli([1, '   ', ' \t ', 'Alice', PHONE, 'secret', 0])
        self.assertEqual(out.count('Name cannot contain only whitespace.'), 2)
        self.assertIn('Created account 1001', out)
        out = self.run_cli([2, 1001, 'secret', 4, '\t', 'Alice Example', PHONE, 0, 0])
        self.assertIn('Name cannot contain only whitespace.', out)
        self.assertIn('Account 1001 | Alice Example', out)
        out = self.run_cli([3, 'admin123', 1, 1, 3, ' ', 'Olive', 5, 0, 4, 0])
        self.assertIn('Name cannot contain only whitespace.', out)
        self.assertIn('11 | Olive | 5.00', out)

    def test_checkout_shows_choices_in_category_order(self):
        self.register()
        self.run_cli([3, 'admin123', 1, 3, 9, 1, 0, 0])
        out = self.run_cli([2, 1001, 'secret', 1, 1, 3, 9, 10, 0, 0, 0])
        crust = out.index('Select Crust')
        size = out.index('Select Size')
        topping = out.index('Select Topping')
        self.assertIn('1 | Thin and Crispy | 0.00', out[:crust])
        self.assertIn('3 | 10 inch | 20.00', out[crust:size])
        self.assertIn('10 | BBQ Chicken | 8.00', out[size:topping])
        self.assertNotIn('9 | Margherita |', out)
        self.assertIn('Wrong category or inactive option.', out)

    def test_success_messages_require_saved_profile_manager_and_order_changes(self):
        self.buy(deposit='48')
        self.run_cli([3, 'admin123', 1, 3, 10, 1, 0, 0])
        original = self.db.read_bytes()
        backup = Path(str(self.db) + '.bak')
        original_backup = backup.read_bytes()
        blocked = Path(str(self.db) + '.bak.tmp')
        manager = [3, 'admin123']
        changes = [
            ([2, 1001, 'secret', 4, 'Alice One', PHONE], 'Profile updated.'),
            ([*manager, 2, 2, 1001, 'Alice Two', PHONE], 'Profile updated.'),
            ([*manager, 1, 1, 3, 'Olive', '2.00'], 'Menu updated.'),
            ([*manager, 1, 2, 9, 'Cheese', '5.00'], 'Menu updated.'),
            ([*manager, 1, 3, 9, 1], 'Option taken off sale.'),
            ([*manager, 1, 4, 10, 1], 'Option put on sale.'),
            ([*manager, 4, 1, 1], 'Order #1 status: Preparing.'),
            ([*manager, 2, 3, 1001, 1], 'Account removed; order history retained.'),
        ]
        # Block the backup write while leaving the current database readable.
        blocked.mkdir()
        for operation, message in changes:
            with self.subTest(operation=operation, saved=False):
                out = self.run_cli([*operation, 0, 0])
                self.assertIn('Change rolled back', out)
                self.assertNotIn(message, out)
                self.assertEqual(self.db.read_bytes(), original)
                self.assertEqual(backup.read_bytes(), original_backup)
        blocked.rmdir()
        for operation, message in changes:
            with self.subTest(operation=operation, saved=True):
                out = self.run_cli([*operation, 0, 0])
                self.assertLess(out.index('Changes saved.'), out.index(message))

    def test_backup_failure_rolls_back_without_touching_primary(self):
        self.register()
        original = self.db.read_bytes()
        Path(str(self.db) + '.bak').mkdir()
        out = self.run_cli([2, 1001, 'secret', 3, 10, 0, 0])
        self.assertNotIn('Balance: 10.00', out)
        self.assertIn('Balance: 0.00', self.run_cli([2, 1001, 'secret', 0, 0]))
        self.assertIn('Change rolled back', out)
        self.assertEqual(self.db.read_bytes(), original)
        self.assertFalse(Path(str(self.db) + '.tmp').exists())

    @unittest.skipUnless(os.name == 'nt', 'Windows file sharing regression')
    def test_file_replace_failure_preserves_backup_and_allows_retry(self):
        from ctypes import wintypes as W
        kernel = C.WinDLL('kernel32', use_last_error=True)
        kernel.CreateFileW.argtypes = [W.LPCWSTR, W.DWORD, W.DWORD, C.c_void_p,
                                      W.DWORD, W.DWORD, W.HANDLE]
        kernel.CreateFileW.restype = W.HANDLE
        kernel.CloseHandle.argtypes = [W.HANDLE]
        cases = ((False, 'primary'), (True, 'primary'), (True, 'backup'))
        for existing_backup, blocked_target in cases:
            with self.subTest(existing_backup=existing_backup, blocked_target=blocked_target):
                db = Path(self.temp.name) / ('%s-%s.db' % (existing_backup, blocked_target))
                backup = Path(str(db) + '.bak')
                self.run_cli([1, 'Alice', PHONE, 'secret', 0], database=db)
                if existing_backup:
                    self.run_cli([2, 1001, 'secret', 3, 10, 0, 0], database=db)
                original = db.read_bytes()
                old_backup = backup.read_bytes() if backup.exists() else None
                # Exercise both final-database failure and backup-publication failure.
                locked = db if blocked_target == 'primary' else backup
                handle = kernel.CreateFileW(str(locked), 0x80000000, 0x1 | 0x2,
                                            None, 3, 0x80, None)
                self.assertNotEqual(handle, W.HANDLE(-1).value, C.get_last_error())
                try:
                    out = self.run_cli([2, 1001, 'secret', 3, 1, 0, 0], database=db)
                finally:
                    kernel.CloseHandle(handle)
                self.assertIn('Change rolled back', out)
                self.assertNotIn('Changes saved.', out)
                self.assertEqual(db.read_bytes(), original)
                if old_backup is None:
                    self.assertFalse(backup.exists())
                else:
                    self.assertEqual(backup.read_bytes(), old_backup)
                for suffix in ('.tmp', '.bak.tmp', '.bak.rollback'):
                    self.assertFalse(Path(str(db) + suffix).exists())
                out = self.run_cli([2, 1001, 'secret', 3, 1, 0, 0], database=db)
                self.assertIn('Changes saved.', out)
                self.assertIn('Balance: 11.00' if existing_backup else 'Balance: 1.00', out)
                self.assertEqual(backup.read_bytes(), original)

    def test_existing_backup_recovery_file_is_not_overwritten(self):
        self.register()
        self.run_cli([2, 1001, 'secret', 3, 10, 0, 0])
        primary = self.db.read_bytes()
        backup = Path(str(self.db) + '.bak')
        old_backup = backup.read_bytes()
        recovery = Path(str(self.db) + '.bak.rollback')
        recovery.write_bytes(b'previous backup awaiting manual recovery')
        out = self.run_cli([2, 1001, 'secret', 3, 1, 0, 0])
        self.assertIn('Change rolled back', out)
        self.assertEqual(self.db.read_bytes(), primary)
        self.assertEqual(backup.read_bytes(), old_backup)
        self.assertEqual(recovery.read_bytes(), b'previous backup awaiting manual recovery')
        recovery.unlink()
        self.assertIn('Changes saved.', self.run_cli([2, 1001, 'secret', 3, 1, 0, 0]))

    def test_legacy_migration_keeps_accounts_balances_orders_and_backup(self):
        old = legacy_fixture()
        self.db.write_bytes(old)
        out = self.run_cli([2, 1001, 'secret', 2, 0, 0])
        self.assertIn('Loaded v1 database', out)
        self.assertIn('Balance: 52.00', out)
        self.assertIn('Completed | order total 48.00', out)
        self.assertEqual(self.db.read_bytes(), old)  # Reading alone never rewrites it.
        self.run_cli([2, 1001, 'secret', 3, 1, 0, 0])
        self.assertTrue(self.db.read_bytes().startswith(b'PIZZADB2'))
        self.assertEqual(Path(str(self.db) + '.bak').read_bytes(), old)
        out = self.run_cli([2, 1001, 'secret', 2, 0, 0])
        self.assertNotIn('Loaded v1', out)
        self.assertIn('Balance: 53.00', out)

    def test_corrupt_database_is_not_overwritten(self):
        for invalid in (b'not a database', legacy_fixture()[:-1], legacy_fixture() + b'extra'):
            self.db.write_bytes(invalid)
            self.assertIn('original file preserved', self.run_cli([0], expected=1))
            self.assertEqual(self.db.read_bytes(), invalid)

    def test_invalid_order_time_is_rejected(self):
        self.buy()
        original = self.db.read_bytes()
        stamp = re.search(rb'\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}', original)
        assert stamp is not None
        for bad in (b'24:00:00', b'12:60:00', b'12:00:60'):
            self.db.write_bytes(original.replace(stamp.group(0), stamp.group(0)[:11] + bad))
            out = self.run_cli([0], expected=1)
            self.assertIn('Invalid/incompatible database', out)
        self.db.write_bytes(original.replace(stamp.group(0), stamp.group(0)[:11] + b'23:59:59'))
        self.assertIn('Pizza Ordering System', self.run_cli([0]))

    def test_save_failure_rolls_back(self):
        missing = Path(self.temp.name) / 'missing' / 'pizza.db'
        out = self.run_cli([1, 'Alice', PHONE, 'secret', 2, 1001, 'secret', 0], database=missing)
        self.assertIn('Change rolled back', out)
        self.assertIn('Invalid credentials', out)
        self.assertFalse(missing.exists())


if __name__ == '__main__':
    unittest.main()
