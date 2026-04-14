/*
 * ADVANCED HOSPITAL BILLING SYSTEM AND RECORDS
 * C HTTP Server - Serves web UI and handles API requests
 * Runs on local network at port 8080
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #define SOCKET_T SOCKET
    #define CLOSE_SOCKET closesocket
    #define SLEEP(ms) Sleep(ms)
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <errno.h>
    #define SOCKET_T int
    #define CLOSE_SOCKET close
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define SLEEP(ms) usleep(ms * 1000)
#endif

#define PORT 8080
#define BUFFER_SIZE 65536
#define MAX_PATIENTS 10000
#define MAX_BILLS 10000
#define DATA_FILE "data/patients.dat"
#define BILLS_FILE "data/bills.dat"
#define COUNTER_FILE "data/counters.dat"

/* ======= DATA STRUCTURES ======= */

typedef struct {
    int id;
    char name[100];
    int age;
    char gender[10];
    char blood_group[5];
    char phone[20];
    char address[200];
    char admission_date[20];
    char discharge_date[20];
    char ward[30];
    char doctor[100];
    char diagnosis[200];
    int is_active;
} Patient;

typedef struct {
    int bill_id;
    int patient_id;
    char patient_name[100];
    char bill_date[20];
    double consultation_fee;
    double room_charges;
    double medicine_charges;
    double lab_charges;
    double surgery_charges;
    double nursing_charges;
    double misc_charges;
    double total_amount;
    double paid_amount;
    double balance;
    char status[20]; /* "Paid", "Partial", "Pending" */
    char payment_mode[20];
    char notes[300];
} Bill;

typedef struct {
    int patient_counter;
    int bill_counter;
} Counters;

/* ======= GLOBAL DATA ======= */
Patient patients[MAX_PATIENTS];
Bill bills[MAX_BILLS];
int patient_count = 0;
int bill_count = 0;
Counters counters = {1000, 5000};

/* ======= FILE PERSISTENCE ======= */

void save_counters() {
    FILE *f = fopen(COUNTER_FILE, "wb");
    if (f) { fwrite(&counters, sizeof(Counters), 1, f); fclose(f); }
}

void load_counters() {
    FILE *f = fopen(COUNTER_FILE, "rb");
    if (f) { fread(&counters, sizeof(Counters), 1, f); fclose(f); }
}

void save_patients() {
    FILE *f = fopen(DATA_FILE, "wb");
    if (!f) { printf("[ERROR] Cannot open %s for writing\n", DATA_FILE); return; }
    fwrite(&patient_count, sizeof(int), 1, f);
    fwrite(patients, sizeof(Patient), patient_count, f);
    fclose(f);
    save_counters();
    printf("[SAVE] %d patients saved.\n", patient_count);
}

void load_patients() {
    FILE *f = fopen(DATA_FILE, "rb");
    if (!f) { printf("[INFO] No patient data file found, starting fresh.\n"); return; }
    fread(&patient_count, sizeof(int), 1, f);
    fread(patients, sizeof(Patient), patient_count, f);
    fclose(f);
    printf("[LOAD] %d patients loaded.\n", patient_count);
}

void save_bills() {
    FILE *f = fopen(BILLS_FILE, "wb");
    if (!f) { printf("[ERROR] Cannot open %s for writing\n", BILLS_FILE); return; }
    fwrite(&bill_count, sizeof(int), 1, f);
    fwrite(bills, sizeof(Bill), bill_count, f);
    fclose(f);
    save_counters();
    printf("[SAVE] %d bills saved.\n", bill_count);
}

void load_bills() {
    FILE *f = fopen(BILLS_FILE, "rb");
    if (!f) { printf("[INFO] No bill data file found, starting fresh.\n"); return; }
    fread(&bill_count, sizeof(int), 1, f);
    fread(bills, sizeof(Bill), bill_count, f);
    fclose(f);
    printf("[LOAD] %d bills loaded.\n", bill_count);
}

/* ======= JSON HELPERS ======= */

void json_escape(const char *src, char *dst, int dst_size) {
    int j = 0;
    for (int i = 0; src[i] && j < dst_size - 2; i++) {
        if (src[i] == '"') { dst[j++] = '\\'; dst[j++] = '"'; }
        else if (src[i] == '\\') { dst[j++] = '\\'; dst[j++] = '\\'; }
        else if (src[i] == '\n') { dst[j++] = '\\'; dst[j++] = 'n'; }
        else if (src[i] == '\r') { dst[j++] = '\\'; dst[j++] = 'r'; }
        else { dst[j++] = src[i]; }
    }
    dst[j] = '\0';
}

char* patient_to_json(Patient *p) {
    static char buf[2048];
    char ename[200], eaddr[400], edoc[200], ediag[400], eward[60];
    json_escape(p->name, ename, sizeof(ename));
    json_escape(p->address, eaddr, sizeof(eaddr));
    json_escape(p->doctor, edoc, sizeof(edoc));
    json_escape(p->diagnosis, ediag, sizeof(ediag));
    json_escape(p->ward, eward, sizeof(eward));
    snprintf(buf, sizeof(buf),
        "{\"id\":%d,\"name\":\"%s\",\"age\":%d,\"gender\":\"%s\","
        "\"blood_group\":\"%s\",\"phone\":\"%s\",\"address\":\"%s\","
        "\"admission_date\":\"%s\",\"discharge_date\":\"%s\","
        "\"ward\":\"%s\",\"doctor\":\"%s\",\"diagnosis\":\"%s\",\"is_active\":%d}",
        p->id, ename, p->age, p->gender, p->blood_group, p->phone,
        eaddr, p->admission_date, p->discharge_date,
        eward, edoc, ediag, p->is_active);
    return buf;
}

char* bill_to_json(Bill *b) {
    static char buf[2048];
    char ename[200], enotes[400];
    json_escape(b->patient_name, ename, sizeof(ename));
    json_escape(b->notes, enotes, sizeof(enotes));
    snprintf(buf, sizeof(buf),
        "{\"bill_id\":%d,\"patient_id\":%d,\"patient_name\":\"%s\","
        "\"bill_date\":\"%s\",\"consultation_fee\":%.2f,\"room_charges\":%.2f,"
        "\"medicine_charges\":%.2f,\"lab_charges\":%.2f,\"surgery_charges\":%.2f,"
        "\"nursing_charges\":%.2f,\"misc_charges\":%.2f,\"total_amount\":%.2f,"
        "\"paid_amount\":%.2f,\"balance\":%.2f,\"status\":\"%s\","
        "\"payment_mode\":\"%s\",\"notes\":\"%s\"}",
        b->bill_id, b->patient_id, ename, b->bill_date,
        b->consultation_fee, b->room_charges, b->medicine_charges,
        b->lab_charges, b->surgery_charges, b->nursing_charges,
        b->misc_charges, b->total_amount, b->paid_amount, b->balance,
        b->status, b->payment_mode, enotes);
    return buf;
}

/* ======= URL DECODE ======= */

void url_decode(char *dst, const char *src, int dst_size) {
    int j = 0;
    for (int i = 0; src[i] && j < dst_size - 1; i++) {
        if (src[i] == '%' && src[i+1] && src[i+2]) {
            char hex[3] = {src[i+1], src[i+2], 0};
            dst[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        } else if (src[i] == '+') {
            dst[j++] = ' ';
        } else {
            dst[j++] = src[i];
        }
    }
    dst[j] = '\0';
}

char* get_param(const char *body, const char *key, char *out, int out_size) {
    char search[128];
    snprintf(search, sizeof(search), "%s=", key);
    const char *p = strstr(body, search);
    if (!p) { out[0] = '\0'; return out; }
    p += strlen(search);
    const char *end = strchr(p, '&');
    int len = end ? (int)(end - p) : (int)strlen(p);
    if (len >= out_size) len = out_size - 1;
    char tmp[1024];
    strncpy(tmp, p, len); tmp[len] = '\0';
    url_decode(out, tmp, out_size);
    return out;
}

double get_param_double(const char *body, const char *key) {
    char tmp[64];
    get_param(body, key, tmp, sizeof(tmp));
    return tmp[0] ? atof(tmp) : 0.0;
}

int get_param_int(const char *body, const char *key) {
    char tmp[32];
    get_param(body, key, tmp, sizeof(tmp));
    return tmp[0] ? atoi(tmp) : 0;
}

/* ======= HTTP RESPONSE HELPERS ======= */

void send_response(SOCKET_T sock, int code, const char *content_type,
                   const char *body, int body_len) {
    char header[512];
    const char *status = (code == 200) ? "OK" :
                         (code == 201) ? "Created" :
                         (code == 404) ? "Not Found" : "Bad Request";
    int hlen = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Connection: close\r\n\r\n",
        code, status, content_type, body_len);
    send(sock, header, hlen, 0);
    if (body && body_len > 0) send(sock, body, body_len, 0);
}

void send_json(SOCKET_T sock, const char *json) {
    send_response(sock, 200, "application/json", json, (int)strlen(json));
}

void send_error(SOCKET_T sock, int code, const char *msg) {
    char buf[256];
    snprintf(buf, sizeof(buf), "{\"error\":\"%s\"}", msg);
    send_response(sock, code, "application/json", buf, (int)strlen(buf));
}

/* ======= API HANDLERS ======= */

/* GET /api/patients */
void api_get_patients(SOCKET_T sock) {
    char *buf = malloc(MAX_PATIENTS * 2048 + 64);
    if (!buf) { send_error(sock, 500, "Memory error"); return; }
    int pos = 0;
    pos += sprintf(buf + pos, "[");
    int first = 1;
    for (int i = 0; i < patient_count; i++) {
        if (!patients[i].is_active) continue;
        if (!first) pos += sprintf(buf + pos, ",");
        char *pj = patient_to_json(&patients[i]);
        pos += sprintf(buf + pos, "%s", pj);
        first = 0;
    }
    pos += sprintf(buf + pos, "]");
    send_json(sock, buf);
    free(buf);
}

/* POST /api/patients */
void api_add_patient(SOCKET_T sock, const char *body) {
    if (patient_count >= MAX_PATIENTS) { send_error(sock, 400, "Max patients reached"); return; }
    Patient *p = &patients[patient_count];
    memset(p, 0, sizeof(Patient));
    p->id = counters.patient_counter++;
    get_param(body, "name", p->name, sizeof(p->name));
    p->age = get_param_int(body, "age");
    get_param(body, "gender", p->gender, sizeof(p->gender));
    get_param(body, "blood_group", p->blood_group, sizeof(p->blood_group));
    get_param(body, "phone", p->phone, sizeof(p->phone));
    get_param(body, "address", p->address, sizeof(p->address));
    get_param(body, "admission_date", p->admission_date, sizeof(p->admission_date));
    get_param(body, "discharge_date", p->discharge_date, sizeof(p->discharge_date));
    get_param(body, "ward", p->ward, sizeof(p->ward));
    get_param(body, "doctor", p->doctor, sizeof(p->doctor));
    get_param(body, "diagnosis", p->diagnosis, sizeof(p->diagnosis));
    p->is_active = 1;
    if (!p->name[0]) { send_error(sock, 400, "Name is required"); return; }
    patient_count++;
    save_patients();
    char resp[2048];
    snprintf(resp, sizeof(resp), "{\"success\":true,\"id\":%d,\"patient\":%s}", p->id, patient_to_json(p));
    send_response(sock, 201, "application/json", resp, (int)strlen(resp));
}

/* PUT /api/patients/:id */
void api_update_patient(SOCKET_T sock, int pid, const char *body) {
    for (int i = 0; i < patient_count; i++) {
        if (patients[i].id == pid) {
            Patient *p = &patients[i];
            char tmp[200];
            if (get_param(body, "name", tmp, sizeof(tmp))[0]) strncpy(p->name, tmp, sizeof(p->name));
            char atmp[8]; get_param(body, "age", atmp, sizeof(atmp));
            if (atmp[0]) p->age = atoi(atmp);
            if (get_param(body, "gender", tmp, sizeof(tmp))[0]) strncpy(p->gender, tmp, sizeof(p->gender));
            if (get_param(body, "blood_group", tmp, sizeof(tmp))[0]) strncpy(p->blood_group, tmp, sizeof(p->blood_group));
            if (get_param(body, "phone", tmp, sizeof(tmp))[0]) strncpy(p->phone, tmp, sizeof(p->phone));
            if (get_param(body, "address", tmp, 200)[0]) strncpy(p->address, tmp, sizeof(p->address));
            if (get_param(body, "admission_date", tmp, sizeof(tmp))[0]) strncpy(p->admission_date, tmp, sizeof(p->admission_date));
            if (get_param(body, "discharge_date", tmp, sizeof(tmp))[0]) strncpy(p->discharge_date, tmp, sizeof(p->discharge_date));
            if (get_param(body, "ward", tmp, sizeof(tmp))[0]) strncpy(p->ward, tmp, sizeof(p->ward));
            if (get_param(body, "doctor", tmp, sizeof(tmp))[0]) strncpy(p->doctor, tmp, sizeof(p->doctor));
            char diag[200]; if (get_param(body, "diagnosis", diag, sizeof(diag))[0]) strncpy(p->diagnosis, diag, sizeof(p->diagnosis));
            save_patients();
            char resp[2048];
            snprintf(resp, sizeof(resp), "{\"success\":true,\"patient\":%s}", patient_to_json(p));
            send_json(sock, resp);
            return;
        }
    }
    send_error(sock, 404, "Patient not found");
}

/* DELETE /api/patients/:id */
void api_delete_patient(SOCKET_T sock, int pid) {
    for (int i = 0; i < patient_count; i++) {
        if (patients[i].id == pid) {
            patients[i].is_active = 0;
            save_patients();
            send_json(sock, "{\"success\":true}");
            return;
        }
    }
    send_error(sock, 404, "Patient not found");
}

/* GET /api/bills */
void api_get_bills(SOCKET_T sock) {
    char *buf = malloc(MAX_BILLS * 2048 + 64);
    if (!buf) { send_error(sock, 500, "Memory error"); return; }
    int pos = sprintf(buf, "[");
    int first = 1;
    for (int i = 0; i < bill_count; i++) {
        if (!first) pos += sprintf(buf + pos, ",");
        char *bj = bill_to_json(&bills[i]);
        pos += sprintf(buf + pos, "%s", bj);
        first = 0;
    }
    pos += sprintf(buf + pos, "]");
    send_json(sock, buf);
    free(buf);
}

/* POST /api/bills */
void api_add_bill(SOCKET_T sock, const char *body) {
    if (bill_count >= MAX_BILLS) { send_error(sock, 400, "Max bills reached"); return; }
    Bill *b = &bills[bill_count];
    memset(b, 0, sizeof(Bill));
    b->bill_id = counters.bill_counter++;
    b->patient_id = get_param_int(body, "patient_id");
    get_param(body, "patient_name", b->patient_name, sizeof(b->patient_name));
    get_param(body, "bill_date", b->bill_date, sizeof(b->bill_date));
    b->consultation_fee = get_param_double(body, "consultation_fee");
    b->room_charges      = get_param_double(body, "room_charges");
    b->medicine_charges  = get_param_double(body, "medicine_charges");
    b->lab_charges       = get_param_double(body, "lab_charges");
    b->surgery_charges   = get_param_double(body, "surgery_charges");
    b->nursing_charges   = get_param_double(body, "nursing_charges");
    b->misc_charges      = get_param_double(body, "misc_charges");
    b->total_amount = b->consultation_fee + b->room_charges + b->medicine_charges +
                      b->lab_charges + b->surgery_charges + b->nursing_charges + b->misc_charges;
    b->paid_amount  = get_param_double(body, "paid_amount");
    b->balance      = b->total_amount - b->paid_amount;
    get_param(body, "status", b->status, sizeof(b->status));
    get_param(body, "payment_mode", b->payment_mode, sizeof(b->payment_mode));
    get_param(body, "notes", b->notes, sizeof(b->notes));
    if (!b->patient_name[0]) { send_error(sock, 400, "Patient name required"); return; }
    bill_count++;
    save_bills();
    char resp[2048];
    snprintf(resp, sizeof(resp), "{\"success\":true,\"bill_id\":%d,\"bill\":%s}", b->bill_id, bill_to_json(b));
    send_response(sock, 201, "application/json", resp, (int)strlen(resp));
}

/* DELETE /api/bills/:id */
void api_delete_bill(SOCKET_T sock, int bid) {
    for (int i = 0; i < bill_count; i++) {
        if (bills[i].bill_id == bid) {
            for (int j = i; j < bill_count - 1; j++) bills[j] = bills[j+1];
            bill_count--;
            save_bills();
            send_json(sock, "{\"success\":true}");
            return;
        }
    }
    send_error(sock, 404, "Bill not found");
}

/* GET /api/stats */
void api_get_stats(SOCKET_T sock) {
    int active = 0, total_p = 0;
    double total_revenue = 0, pending = 0;
    for (int i = 0; i < patient_count; i++) {
        if (patients[i].is_active) active++;
        total_p++;
    }
    for (int i = 0; i < bill_count; i++) {
        total_revenue += bills[i].total_amount;
        pending += bills[i].balance;
    }
    char buf[512];
    snprintf(buf, sizeof(buf),
        "{\"total_patients\":%d,\"active_patients\":%d,"
        "\"total_bills\":%d,\"total_revenue\":%.2f,\"pending_balance\":%.2f}",
        total_p, active, bill_count, total_revenue, pending);
    send_json(sock, buf);
}

/* ======= STATIC FILE SERVING ======= */

const char *get_mime(const char *path) {
    if (strstr(path, ".html")) return "text/html";
    if (strstr(path, ".css"))  return "text/css";
    if (strstr(path, ".js"))   return "application/javascript";
    if (strstr(path, ".png"))  return "image/png";
    if (strstr(path, ".ico"))  return "image/x-icon";
    return "text/plain";
}

void serve_file(SOCKET_T sock, const char *filepath) {
    FILE *f = fopen(filepath, "rb");
    if (!f) { send_error(sock, 404, "File not found"); return; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *buf = malloc(size);
    if (!buf) { fclose(f); send_error(sock, 500, "Memory error"); return; }
    fread(buf, 1, size, f);
    fclose(f);
    send_response(sock, 200, get_mime(filepath), buf, (int)size);
    free(buf);
}

/* ======= REQUEST ROUTER ======= */

void handle_request(SOCKET_T sock, char *request) {
    char method[8], path[256];
    sscanf(request, "%7s %255s", method, path);
    printf("[%s] %s\n", method, path);

    /* Find body (after \r\n\r\n) */
    char *body = strstr(request, "\r\n\r\n");
    body = body ? body + 4 : "";

    /* Route API calls */
    if (strcmp(path, "/api/patients") == 0) {
        if (strcmp(method, "GET") == 0) api_get_patients(sock);
        else if (strcmp(method, "POST") == 0) api_add_patient(sock, body);
        else send_error(sock, 400, "Method not allowed");
        return;
    }
    if (strncmp(path, "/api/patients/", 14) == 0) {
        int pid = atoi(path + 14);
        if (strcmp(method, "PUT") == 0) api_update_patient(sock, pid, body);
        else if (strcmp(method, "DELETE") == 0) api_delete_patient(sock, pid);
        else send_error(sock, 400, "Method not allowed");
        return;
    }
    if (strcmp(path, "/api/bills") == 0) {
        if (strcmp(method, "GET") == 0) api_get_bills(sock);
        else if (strcmp(method, "POST") == 0) api_add_bill(sock, body);
        else send_error(sock, 400, "Method not allowed");
        return;
    }
    if (strncmp(path, "/api/bills/", 11) == 0) {
        int bid = atoi(path + 11);
        if (strcmp(method, "DELETE") == 0) api_delete_bill(sock, bid);
        else send_error(sock, 400, "Method not allowed");
        return;
    }
    if (strcmp(path, "/api/stats") == 0) {
        api_get_stats(sock);
        return;
    }

    /* Serve static files */
    char filepath[512];
    if (strcmp(path, "/") == 0 || strcmp(path, "/index.html") == 0) {
        snprintf(filepath, sizeof(filepath), "web/index.html");
    } else {
        snprintf(filepath, sizeof(filepath), "web%s", path);
    }
    serve_file(sock, filepath);
}

/* ======= MAIN SERVER LOOP ======= */

int main() {
    printf("================================================\n");
    printf("  ADVANCED HOSPITAL BILLING SYSTEM & RECORDS   \n");
    printf("================================================\n");

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        printf("[ERROR] WSAStartup failed\n"); return 1;
    }
#endif

    /* Load existing data */
    load_counters();
    load_patients();
    load_bills();

    SOCKET_T server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == INVALID_SOCKET) {
        printf("[ERROR] Cannot create socket\n"); return 1;
    }

    int opt = 1;
#ifdef _WIN32
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("[ERROR] Bind failed on port %d\n", PORT); return 1;
    }
    if (listen(server_sock, 10) == SOCKET_ERROR) {
        printf("[ERROR] Listen failed\n"); return 1;
    }

    printf("[SERVER] Running at http://localhost:%d\n", PORT);
    printf("[SERVER] Access from LAN: http://<your-ip>:%d\n", PORT);
    printf("[SERVER] Press Ctrl+C to stop\n\n");

    while (1) {
        struct sockaddr_in client_addr;
#ifdef _WIN32
        int client_len = sizeof(client_addr);
#else
        socklen_t client_len = sizeof(client_addr);
#endif
        SOCKET_T client = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client == INVALID_SOCKET) continue;

        char *buffer = calloc(BUFFER_SIZE, 1);
        if (!buffer) { CLOSE_SOCKET(client); continue; }

        int received = recv(client, buffer, BUFFER_SIZE - 1, 0);
        if (received > 0) {
            buffer[received] = '\0';
            handle_request(client, buffer);
        }
        free(buffer);
        CLOSE_SOCKET(client);
    }

    CLOSE_SOCKET(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
