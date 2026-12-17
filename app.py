# Simple web screen for the C program. All the logic is in the C file.
import subprocess
import streamlit as st

st.title("Address Translation Simulator")

# Compile the C program
build = subprocess.run(["gcc", "-o", "translate", "address_translation.c"],
                       capture_output=True, text=True)
if build.returncode != 0:
    st.error(build.stderr)
    st.stop()

mode = st.selectbox("Mode", ["IA-32", "PAE", "x86-64"])
address = st.text_input("Address (hex)", "3025")

if st.button("Run"):
    number = ["IA-32", "PAE", "x86-64"].index(mode) + 1
    run = subprocess.run(["./translate"], input=f"{number} {address}\n0\n",
                         capture_output=True, text=True, timeout=10)
    st.code(run.stdout)
