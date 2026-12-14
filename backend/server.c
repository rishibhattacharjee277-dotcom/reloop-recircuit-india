#ifdef _WIN32
  #define _CRT_SECURE_NO_WARNINGS
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  typedef SOCKET sock_t;
  #define CLOSE_SOCK(s) closesocket(s)
  #define SOCK_ERR INVALID_SOCKET
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  typedef int sock_t;
  #define CLOSE_SOCK(s) close(s)
  #define SOCK_ERR (-1)
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PORT 8080
#define MAX_CENTRES 64
#define MAX_REQUESTS 256
#define BUF_SIZE 65536

typedef struct {
  char id[32];
  char name[96];
  char city[48];
  char categories[160]; /* comma-separated */
  int capacity;
  int slaHours;
  double rating;
  int active;
} Centre;

typedef struct {
  char id[32];
  char owner[64];
  char category[32];
  char model[64];
  char condition[32];
  char city[48];
  char centreId[32];
  char centreName[96];
  int score;
  char status[24];
  char createdAt[32];
} DeviceRequest;

static Centre centres[MAX_CENTRES];
static int centre_count = 0;

static DeviceRequest requests[MAX_REQUESTS];
static int request_count = 0;

static void safe_copy(char *dst, const char *src, size_t n) {
  if (n == 0) return;
  strncpy(dst, src ? src : "", n - 1);
  dst[n - 1] = '\0';
}

static int str_eq_ci(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    a++;
    b++;
  }
  return *a == '\0' && *b == '\0';
}

static int has_category(const char *cats, const char *target) {
  char buf[160];
  safe_copy(buf, cats, sizeof(buf));
  char *tok = strtok(buf, ",");
  while (tok) {
    while (*tok == ' ') tok++;
    size_t len = strlen(tok);
    while (len > 0 && tok[len - 1] == ' ') tok[--len] = '\0';
    if (str_eq_ci(tok, target)) return 1;
    tok = strtok(NULL, ",");
  }
  return 0;
}

/* 5-signal DSA matching algorithm */
static int score_centre(const Centre *c, const char *city, const char *category) {
  if (!c->active) return -1;
  int city_pts = str_eq_ci(c->city, city) ? 40 : 10;
  int cat_pts = has_category(c->categories, category) ? 25 : 0;
  int cap_pts = (int)((c->capacity / 100.0) * 15.0 + 0.5);
  if (cap_pts > 15) cap_pts = 15;
  int sla_pts = (c->slaHours <= 24) ? 10 : (c->slaHours <= 48 ? 7 : 4);
  int rating_pts = (int)((c->rating / 5.0) * 10.0 + 0.5);
  return city_pts + cat_pts + cap_pts + sla_pts + rating_pts;
}

static void init_demo_data(void) {
  centre_count = 10;
  Centre defaults[10] = {
    {"c1", "EcoCycle Okhla Hub", "Delhi", "Laptop, Smartphone, Server/IT, Battery", 85, 24, 4.8, 1},
    {"c2", "Sahyadri E-Waste Works", "Mumbai", "Laptop, Smartphone, Appliance", 70, 24, 4.7, 1},
    {"c3", "Silicon Valley GreenNode", "Bengaluru", "Laptop, Server/IT, Smartphone, Battery", 110, 24, 4.9, 1},
    {"c4", "Coromandel Recircuit", "Chennai", "Appliance, Laptop, Battery", 60, 48, 4.6, 1},
    {"c5", "Deccan Reclaim Lab", "Hyderabad", "Server/IT, Laptop, Smartphone", 90, 24, 4.8, 1},
    {"c6", "Hooghly CleanTech Depot", "Kolkata", "Laptop, Smartphone, Appliance, Battery", 55, 48, 4.5, 1},
    {"c7", "Mula-Mutha Circuit Care", "Pune", "Laptop, Smartphone, Server/IT", 75, 24, 4.7, 1},
    {"c8", "Sabarmati GreenLoop", "Ahmedabad", "Appliance, Battery, Smartphone", 50, 48, 4.4, 1},
    {"c9", "PinkCity E-Recovery", "Jaipur", "Smartphone, Laptop, Appliance", 45, 72, 4.5, 1},
    {"c10", "Malabar Coastal Recycle", "Kochi", "Laptop, Smartphone, Battery, Appliance", 65, 48, 4.6, 1}
  };
  memcpy(centres, defaults, sizeof(defaults));

  request_count = 4;
  DeviceRequest reqs[4] = {
    {"EW-261214-1042", "Ananya Verma", "Laptop", "Dell XPS 13", "Working", "Delhi", "c1", "EcoCycle Okhla Hub", 96, "Waiting", "2026-12-14 10:15"},
    {"EW-261214-2088", "Rohan Nair", "Server/IT", "HP ProLiant DL360", "Damaged", "Bengaluru", "c3", "Silicon Valley GreenNode", 98, "In Transit", "2026-12-14 11:30"},
    {"EW-261214-3190", "Meera Iyer", "Smartphone", "Pixel 7a", "Dead", "Mumbai", "c2", "Sahyadri E-Waste Works", 93, "Completed", "2026-12-14 14:05"},
    {"EW-261214-4512", "Kabir Das", "Battery", "UPS 12V Pack", "Dead", "Kolkata", "c6", "Hooghly CleanTech Depot", 88, "Waiting", "2026-12-14 16:40"}
  };
  memcpy(requests, reqs, sizeof(reqs));
}

/* Minimal JSON string extractor for flat objects */
static int json_get_str(const char *json, const char *key, char *out, size_t out_sz) {
  char pat[64];
  snprintf(pat, sizeof(pat), "\"%s\"", key);
  const char *p = strstr(json, pat);
  if (!p) return 0;
  p += strlen(pat);
  while (*p && (*p == ' ' || *p == ':' || *p == '\t')) p++;
  if (*p != '"') return 0;
  p++;
  size_t i = 0;
  while (*p && *p != '"' && i < out_sz - 1) {
    if (*p == '\\' && *(p + 1)) p++;
    out[i++] = *p++;
  }
  out[i] = '\0';
  return 1;
}

static int json_get_num(const char *json, const char *key, double *out) {
  char pat[64];
  snprintf(pat, sizeof(pat), "\"%s\"", key);
  const char *p = strstr(json, pat);
  if (!p) return 0;
  p += strlen(pat);
  while (*p && (*p == ' ' || *p == ':' || *p == '\t')) p++;
  if (*p == '"') p++;
  char *end = NULL;
  double val = strtod(p, &end);
  if (end == p) return 0;
  *out = val;
  return 1;
}

static void json_escape(const char *src, char *dst, size_t dst_sz) {
  size_t j = 0;
  for (size_t i = 0; src[i] && j + 2 < dst_sz; i++) {
    if (src[i] == '"' || src[i] == '\\') {
      dst[j++] = '\\';
      dst[j++] = src[i];
    } else if ((unsigned char)src[i] >= 32) {
      dst[j++] = src[i];
    }
  }
  dst[j] = '\0';
}

static void send_response(sock_t client, int status, const char *status_text, const char *content_type, const char *body, size_t body_len) {
  char header[512];
  int hlen = snprintf(header, sizeof(header),
    "HTTP/1.1 %d %s\r\n"
    "Content-Type: %s\r\n"
    "Content-Length: %zu\r\n"
    "Access-Control-Allow-Origin: *\r\n"
    "Access-Control-Allow-Methods: GET, POST, PATCH, DELETE, OPTIONS\r\n"
    "Access-Control-Allow-Headers: Content-Type\r\n"
    "Connection: close\r\n\r\n",
    status, status_text, content_type, body_len);
  send(client, header, hlen, 0);
  if (body && body_len > 0) {
    size_t sent = 0;
    while (sent < body_len) {
      int n = send(client, body + sent, (int)(body_len - sent), 0);
      if (n <= 0) break;
      sent += (size_t)n;
    }
  }
}

static void send_json(sock_t client, int status, const char *status_text, const char *json) {
  send_response(client, status, status_text, "application/json; charset=utf-8", json, strlen(json));
}

static void build_centres_json(char *out, size_t out_sz) {
  size_t pos = 0;
  pos += (size_t)snprintf(out + pos, out_sz - pos, "[");
  for (int i = 0; i < centre_count; i++) {
    char ename[192], ecity[96], ecats[320];
    json_escape(centres[i].name, ename, sizeof(ename));
    json_escape(centres[i].city, ecity, sizeof(ecity));
    json_escape(centres[i].categories, ecats, sizeof(ecats));
    pos += (size_t)snprintf(out + pos, out_sz - pos,
      "%s{\"id\":\"%s\",\"name\":\"%s\",\"city\":\"%s\",\"categories\":\"%s\",\"capacity\":%d,\"slaHours\":%d,\"rating\":%.1f,\"active\":%s}",
      i > 0 ? "," : "",
      centres[i].id, ename, ecity, ecats,
      centres[i].capacity, centres[i].slaHours, centres[i].rating,
      centres[i].active ? "true" : "false");
  }
  snprintf(out + pos, out_sz - pos, "]");
}

static void build_requests_json(char *out, size_t out_sz) {
  size_t pos = 0;
  pos += (size_t)snprintf(out + pos, out_sz - pos, "[");
  for (int i = 0; i < request_count; i++) {
    char eowner[128], emodel[128], ecity[96], ecname[192];
    json_escape(requests[i].owner, eowner, sizeof(eowner));
    json_escape(requests[i].model, emodel, sizeof(emodel));
    json_escape(requests[i].city, ecity, sizeof(ecity));
    json_escape(requests[i].centreName, ecname, sizeof(ecname));
    pos += (size_t)snprintf(out + pos, out_sz - pos,
      "%s{\"id\":\"%s\",\"owner\":\"%s\",\"category\":\"%s\",\"model\":\"%s\",\"condition\":\"%s\",\"city\":\"%s\",\"centreId\":\"%s\",\"centreName\":\"%s\",\"score\":%d,\"status\":\"%s\",\"createdAt\":\"%s\"}",
      i > 0 ? "," : "",
      requests[i].id, eowner, requests[i].category, emodel, requests[i].condition,
      ecity, requests[i].centreId, ecname, requests[i].score, requests[i].status, requests[i].createdAt);
  }
  snprintf(out + pos, out_sz - pos, "]");
}

static void serve_index_html(sock_t client) {
  const char *paths[] = {"frontend/index.html", "../frontend/index.html", "index.html"};
  FILE *f = NULL;
  for (int i = 0; i < 3; i++) {
    f = fopen(paths[i], "rb");
    if (f) break;
  }
  if (!f) {
    send_json(client, 404, "Not Found", "{\"error\":\"frontend/index.html not found\"}");
    return;
  }
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  fseek(f, 0, SEEK_SET);
  char *html = (char *)malloc((size_t)sz + 1);
  if (!html) {
    fclose(f);
    send_json(client, 500, "Internal Server Error", "{\"error\":\"Out of memory\"}");
    return;
  }
  size_t rd = fread(html, 1, (size_t)sz, f);
  fclose(f);
  send_response(client, 200, "OK", "text/html; charset=utf-8", html, rd);
  free(html);
}

static void get_query_param(const char *path, const char *key, char *out, size_t out_sz) {
  out[0] = '\0';
  const char *q = strchr(path, '?');
  if (!q) return;
  q++;
  char pat[64];
  snprintf(pat, sizeof(pat), "%s=", key);
  const char *p = strstr(q, pat);
  if (!p) return;
  p += strlen(pat);
  size_t i = 0;
  while (*p && *p != '&' && i < out_sz - 1) {
    out[i++] = *p++;
  }
  out[i] = '\0';
}

static void handle_client(sock_t client) {
  static char req_buf[BUF_SIZE];
  int total = 0;
  int n = recv(client, req_buf, sizeof(req_buf) - 1, 0);
  if (n <= 0) {
    CLOSE_SOCK(client);
    return;
  }
  total = n;
  req_buf[total] = '\0';

  char method[16] = {0}, path[256] = {0};
  if (sscanf(req_buf, "%15s %255s", method, path) < 2) {
    CLOSE_SOCK(client);
    return;
  }

  if (strcmp(method, "OPTIONS") == 0) {
    send_response(client, 204, "No Content", "text/plain", "", 0);
    CLOSE_SOCK(client);
    return;
  }

  const char *body = strstr(req_buf, "\r\n\r\n");
  body = body ? body + 4 : "";

  if (strcmp(method, "GET") == 0 && (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0)) {
    serve_index_html(client);
  } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/health") == 0) {
    send_json(client, 200, "OK", "{\"status\":\"ok\",\"engine\":\"C-Backend\"}");
  } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/centres") == 0) {
    static char out[BUF_SIZE];
    build_centres_json(out, sizeof(out));
    send_json(client, 200, "OK", out);
  } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/centres") == 0) {
    if (centre_count >= MAX_CENTRES) {
      send_json(client, 400, "Bad Request", "{\"error\":\"Max centres reached\"}");
    } else {
      Centre c;
      memset(&c, 0, sizeof(c));
      snprintf(c.id, sizeof(c.id), "c%ld", (long)time(NULL) % 100000 + centre_count + 1);
      json_get_str(body, "name", c.name, sizeof(c.name));
      json_get_str(body, "city", c.city, sizeof(c.city));
      json_get_str(body, "categories", c.categories, sizeof(c.categories));
      double cap = 40, sla = 24, rat = 4.7;
      json_get_num(body, "capacity", &cap);
      json_get_num(body, "slaHours", &sla);
      json_get_num(body, "rating", &rat);
      c.capacity = (int)cap;
      c.slaHours = (int)sla;
      c.rating = rat;
      c.active = 1;
      if (!c.name[0] || !c.city[0]) {
        send_json(client, 400, "Bad Request", "{\"error\":\"Name and city are required\"}");
      } else {
        for (int i = centre_count; i > 0; i--) centres[i] = centres[i - 1];
        centres[0] = c;
        centre_count++;
        send_json(client, 201, "Created", "{\"ok\":true}");
      }
    }
  } else if (strncmp(path, "/api/centres/toggle", 19) == 0) {
    char id[32];
    get_query_param(path, "id", id, sizeof(id));
    int found = 0;
    for (int i = 0; i < centre_count; i++) {
      if (strcmp(centres[i].id, id) == 0) {
        centres[i].active = !centres[i].active;
        found = 1;
        break;
      }
    }
    send_json(client, found ? 200 : 404, found ? "OK" : "Not Found", found ? "{\"ok\":true}" : "{\"error\":\"Centre not found\"}");
  } else if (strcmp(method, "DELETE") == 0 && strncmp(path, "/api/centres", 12) == 0) {
    char id[32];
    get_query_param(path, "id", id, sizeof(id));
    int found = 0;
    for (int i = 0; i < centre_count; i++) {
      if (strcmp(centres[i].id, id) == 0) {
        for (int j = i; j < centre_count - 1; j++) centres[j] = centres[j + 1];
        centre_count--;
        found = 1;
        break;
      }
    }
    send_json(client, found ? 200 : 404, found ? "OK" : "Not Found", found ? "{\"ok\":true}" : "{\"error\":\"Centre not found\"}");
  } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/requests") == 0) {
    static char out[BUF_SIZE];
    build_requests_json(out, sizeof(out));
    send_json(client, 200, "OK", out);
  } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/requests") == 0) {
    if (request_count >= MAX_REQUESTS) {
      send_json(client, 400, "Bad Request", "{\"error\":\"Request queue full\"}");
    } else {
      DeviceRequest r;
      memset(&r, 0, sizeof(r));
      json_get_str(body, "owner", r.owner, sizeof(r.owner));
      json_get_str(body, "category", r.category, sizeof(r.category));
      json_get_str(body, "model", r.model, sizeof(r.model));
      json_get_str(body, "condition", r.condition, sizeof(r.condition));
      json_get_str(body, "city", r.city, sizeof(r.city));

      int best_idx = -1, best_score = -1;
      for (int i = 0; i < centre_count; i++) {
        int s = score_centre(&centres[i], r.city, r.category);
        if (s > best_score) {
          best_score = s;
          best_idx = i;
        }
      }
      if (best_idx < 0) {
        send_json(client, 400, "Bad Request", "{\"error\":\"No active centres available\"}");
      } else {
        int code = 1000 + (rand() % 9000);
        snprintf(r.id, sizeof(r.id), "EW-261214-%d", code);
        safe_copy(r.centreId, centres[best_idx].id, sizeof(r.centreId));
        safe_copy(r.centreName, centres[best_idx].name, sizeof(r.centreName));
        r.score = best_score;
        safe_copy(r.status, "Waiting", sizeof(r.status));
        safe_copy(r.createdAt, "2026-12-14 Just now", sizeof(r.createdAt));

        for (int i = request_count; i > 0; i--) requests[i] = requests[i - 1];
        requests[0] = r;
        request_count++;

        char resp[512], ecname[192];
        json_escape(r.centreName, ecname, sizeof(ecname));
        snprintf(resp, sizeof(resp),
          "{\"id\":\"%s\",\"centreName\":\"%s\",\"score\":%d,\"status\":\"%s\"}",
          r.id, ecname, r.score, r.status);
        send_json(client, 201, "Created", resp);
      }
    }
  } else if (strcmp(method, "POST") == 0 && strncmp(path, "/api/requests/advance", 21) == 0) {
    char id[32];
    get_query_param(path, "id", id, sizeof(id));
    int found = 0;
    for (int i = 0; i < request_count; i++) {
      if (str_eq_ci(requests[i].id, id)) {
        if (strcmp(requests[i].status, "Waiting") == 0) safe_copy(requests[i].status, "In Transit", sizeof(requests[i].status));
        else if (strcmp(requests[i].status, "In Transit") == 0) safe_copy(requests[i].status, "Completed", sizeof(requests[i].status));
        found = 1;
        break;
      }
    }
    send_json(client, found ? 200 : 404, found ? "OK" : "Not Found", found ? "{\"ok\":true}" : "{\"error\":\"Request not found\"}");
  } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/reset") == 0) {
    init_demo_data();
    send_json(client, 200, "OK", "{\"ok\":true}");
  } else {
    send_json(client, 404, "Not Found", "{\"error\":\"Endpoint not found\"}");
  }

  CLOSE_SOCK(client);
}

int main(void) {
  srand((unsigned int)time(NULL));
  init_demo_data();

#ifdef _WIN32
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    fprintf(stderr, "WSAStartup failed\n");
    return 1;
  }
#endif

  sock_t server = socket(AF_INET, SOCK_STREAM, 0);
  if (server == SOCK_ERR) {
    fprintf(stderr, "Failed to create socket\n");
    return 1;
  }

  int opt = 1;
  setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(PORT);

  if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    fprintf(stderr, "Bind failed on port %d\n", PORT);
    CLOSE_SOCK(server);
    return 1;
  }

  if (listen(server, 16) < 0) {
    fprintf(stderr, "Listen failed\n");
    CLOSE_SOCK(server);
    return 1;
  }

  printf("ReLoop C Backend running at http://localhost:%d\n", PORT);
  fflush(stdout);

  while (1) {
    struct sockaddr_in caddr;
    socklen_t clen = sizeof(caddr);
    sock_t client = accept(server, (struct sockaddr *)&caddr, &clen);
    if (client != SOCK_ERR) {
      handle_client(client);
    }
  }

  CLOSE_SOCK(server);
#ifdef _WIN32
  WSACleanup();
#endif
  return 0;
}
