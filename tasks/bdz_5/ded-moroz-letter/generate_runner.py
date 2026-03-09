import base64

with open("runner_template.py") as f:
    template = f.read()

with open("present_selector", "rb") as f:
    encoded = base64.b64encode(f.read()).decode()

with open("runner.py", "w") as f:
    f.write(template.replace('PRESENT_SELECTOR_PLACEHOLDER', encoded))
