"""Black-box integration tests. Each test uses an isolated temporary database."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

EXE = str(Path(sys.argv.pop(1)).resolve())


class PizzaTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.db = Path(self.temp.name) / 'pizza.db'

    def run_cli(self, lines, expected=0, database=None):
        env = dict(os.environ, PIZZA_MANAGER_PASSWORD='admin123')
        result = subprocess.run([EXE, str(database or self.db)],
                                input='\n'.join(map(str, lines)) + '\n',
                                text=True, capture_output=True, timeout=10, env=env)
        self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
        return result.stdout + result.stderr

    def register(self):
        self.assertIn('Created account 1001', self.run_cli([1, 'Alice', '12345', 'secret', 0]))

    def buy(self):
        self.register()
        return self.run_cli([2, 1001, 'secret', 3, '100.00', 1, 1, 3, 9, 2, 1, 2, 0, 0])

    def test_payment_history_statistics_and_restart(self):
        out = self.buy()
        self.assertIn('Order #1 paid', out)
        self.assertIn('Balance: 52.00', out)
        out = self.run_cli([2, 1001, 'secret', 2, 0, 3, 'admin123', 3, 0, 0])
        self.assertIn('unit 24.00 | total 48.00', out)
        self.assertIn('Paid orders: 1', out)
        self.assertIn('Pizzas sold: 2', out)
        self.assertIn('Revenue: 48.00', out)

    def test_insufficient_funds_cancel_and_bad_inputs(self):
        self.register()
        out = self.run_cli(['abc', 2, 1001, 'secret', 1, 3, 1, 3, 9, 1,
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
        out = self.run_cli([3, 'admin123', 2, 1, 'Bob', '222', 'pw',
                            2, 2, 1001, 'Robert', '333',
                            1, 1, 3, 'Vegetarian', '5.50',
                            1, 3, 11, 2, 3, 1001, 1, 0, 0])
        self.assertIn('Profile updated', out)
        self.assertIn('Menu updated', out)
        self.assertIn('Option removed', out)
        self.assertIn('Account removed', out)
        out = self.run_cli([2, 1001, 'pw', 1, 'New', '444', 'newpw', 0])
        self.assertIn('Invalid credentials', out)
        self.assertIn('Created account 1002', out)

    def test_cancel_payment_and_authentication(self):
        self.register()
        out = self.run_cli([2, 1001, 'wrong', 3, 'wrong', 2, 1001, 'secret',
                            3, '100', 1, 1, 3, 9, 1, 0, 2, 0, 0])
        self.assertEqual(out.count('Invalid credentials'), 2)
        self.assertIn('Balance: 100.00', out)
        self.assertIn('No orders yet', out)

    def test_eof_does_not_create_partial_customer_or_payment(self):
        self.run_cli([1, 'Partial'])
        self.assertFalse(self.db.exists())
        self.register()
        self.run_cli([2, 1001, 'secret', 3, '100', 1, 1, 3, 9, 1])
        out = self.run_cli([2, 1001, 'secret', 2, 0, 0])
        self.assertIn('Balance: 100.00', out)
        self.assertIn('No orders yet', out)

    def test_corrupt_database_is_not_overwritten(self):
        self.db.write_bytes(b'not a database')
        self.assertIn('original file preserved', self.run_cli([0], expected=1))
        self.assertEqual(self.db.read_bytes(), b'not a database')

    def test_save_failure_rolls_back(self):
        missing = Path(self.temp.name) / 'missing' / 'pizza.db'
        out = self.run_cli([1, 'Alice', '123', 'secret', 2, 1001, 'secret', 0], database=missing)
        self.assertIn('Change rolled back', out)
        self.assertIn('Invalid credentials', out)
        self.assertFalse(missing.exists())


if __name__ == '__main__':
    unittest.main()
