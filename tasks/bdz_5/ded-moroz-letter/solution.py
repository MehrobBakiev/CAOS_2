import base64

text = '''
Дорогой Дедушка Мороз,
В этом году я вёл себя хорошо!
Подари мне, пожалуйста, машинку
'''.strip()

print(base64.b64encode(text.encode('utf-8')).decode('ascii'))