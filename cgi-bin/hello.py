import os   # Access CGI environment variables
import sys  # Access standard output

query = os.environ.get("QUERY_STRING", "")

# Send output through the CGI pipe
sys.stdout.write("Content-Type: text/plain\r\n")
sys.stdout.write("\r\n")
sys.stdout.write("Hello from CGI!\n")
sys.stdout.write("Query: " + query + "\n")
