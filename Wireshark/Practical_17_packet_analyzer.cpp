#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
using namespace std;

int total = 0, ethernetCount = 0, ipCount = 0, tcpCount = 0, udpCount = 0;
int shownTcp = 0, shownUdp = 0, limitShow = 3;

uint16_t be16(const uint8_t* p) { return (p[0] << 8) | p[1]; }
uint32_t be32(const uint8_t* p) {
    return ((uint32_t)be16(p) << 16) | be16(p + 2);
}
uint32_t le32(const uint8_t* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

string mac(const uint8_t* p) {
    char s[18];
    sprintf(s, "%02x:%02x:%02x:%02x:%02x:%02x",
            p[0], p[1], p[2], p[3], p[4], p[5]);
    return s;
}

string ipAddr(const uint8_t* p) {
    char s[16];
    sprintf(s, "%d.%d.%d.%d", p[0], p[1], p[2], p[3]);
    return s;
}

bool ipChecksumOk(const uint8_t* p, int len) {
    uint32_t sum = 0;
    for (int i = 0; i + 1 < len; i += 2) sum += be16(p + i);
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return sum == 0xFFFF;
}

void analyze(const uint8_t* data, int len, int linkType) {
    total++;
    const uint8_t* ip = NULL;
    const uint8_t* eth = NULL;
    int ipLen = 0;

    if (linkType == 1) {
        if (len < 14) return;
        eth = data;
        ethernetCount++;
        if (be16(data + 12) != 0x0800) return;
        ip = data + 14;
        ipLen = len - 14;
    } else if (linkType == 0) {
        if (len < 4 || le32(data) != 2) return;
        ip = data + 4;
        ipLen = len - 4;
    } else if (linkType == 101) {
        ip = data;
        ipLen = len;
    } else {
        return;
    }

    if (ipLen < 20 || (ip[0] >> 4) != 4) return;
    int ihl = (ip[0] & 0x0F) * 4;
    if (ihl < 20 || ipLen < ihl) return;
    ipCount++;

    int protocol = ip[9];
    const uint8_t* seg = ip + ihl;
    int segLen = ipLen - ihl;

    bool isTcp = protocol == 6 && segLen >= 20;
    bool isUdp = protocol == 17 && segLen >= 8;
    if (isTcp) tcpCount++;
    if (isUdp) udpCount++;

    if (!(isTcp && shownTcp < limitShow) && !(isUdp && shownUdp < limitShow))
        return;
    if (isTcp) shownTcp++; else shownUdp++;

    printf("\n==================== Packet %d (%d bytes) ====================\n",
           total, len);

    if (eth) {
        printf("--- Ethernet header (14 bytes) ---\n");
        printf("  Destination MAC : %s\n", mac(eth).c_str());
        printf("  Source MAC      : %s\n", mac(eth + 6).c_str());
        printf("  EtherType       : 0x%04x (IPv4)\n", be16(eth + 12));
    } else {
        printf("--- No Ethernet header (loopback capture) ---\n");
    }

    int totalLength = be16(ip + 2);
    int flags = be16(ip + 6);

    printf("--- IPv4 header (%d bytes) ---\n", ihl);
    printf("  Version         : %d\n", ip[0] >> 4);
    printf("  Header length   : %d bytes\n", ihl);
    printf("  DSCP / ECN      : 0x%02x\n", ip[1]);
    printf("  Total length    : %d\n", totalLength);
    printf("  Identification  : 0x%04x\n", be16(ip + 4));
    printf("  Flags           : DF=%d MF=%d\n",
           (flags >> 14) & 1, (flags >> 13) & 1);
    printf("  Fragment offset : %d\n", (flags & 0x1FFF) * 8);
    printf("  TTL             : %d\n", ip[8]);
    printf("  Protocol        : %d (%s)\n", protocol, isTcp ? "TCP" : "UDP");
    printf("  Header checksum : 0x%04x (%s)\n", be16(ip + 10),
           ipChecksumOk(ip, ihl) ? "correct"
                                 : "not filled in / offloaded to hardware");
    printf("  Source IP       : %s\n", ipAddr(ip + 12).c_str());
    printf("  Destination IP  : %s\n", ipAddr(ip + 16).c_str());

    if (totalLength >= ihl && totalLength - ihl < segLen)
        segLen = totalLength - ihl;

    if (isTcp) {
        int offset = (seg[12] >> 4) * 4;
        int f = seg[13];
        printf("--- TCP header (%d bytes) ---\n", offset);
        printf("  Source port     : %d\n", be16(seg));
        printf("  Destination port: %d\n", be16(seg + 2));
        printf("  Sequence number : %u\n", (unsigned)be32(seg + 4));
        printf("  Ack number      : %u\n", (unsigned)be32(seg + 8));
        printf("  Flags           : %s%s%s%s%s%s\n",
               (f & 0x02) ? "SYN " : "", (f & 0x10) ? "ACK " : "",
               (f & 0x08) ? "PSH " : "", (f & 0x01) ? "FIN " : "",
               (f & 0x04) ? "RST " : "", (f & 0x20) ? "URG " : "");
        printf("  Window size     : %d\n", be16(seg + 14));
        printf("  Checksum        : 0x%04x\n", be16(seg + 16));
        printf("  Urgent pointer  : %d\n", be16(seg + 18));
        printf("  Payload         : %d bytes\n",
               segLen > offset ? segLen - offset : 0);
    } else {
        printf("--- UDP header (8 bytes) ---\n");
        printf("  Source port     : %d\n", be16(seg));
        printf("  Destination port: %d\n", be16(seg + 2));
        printf("  Length          : %d\n", be16(seg + 4));
        printf("  Checksum        : 0x%04x\n", be16(seg + 6));
        printf("  Payload         : %d bytes\n", be16(seg + 4) - 8);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <capture.pcapng> [packets to show]"
             << endl;
        return 1;
    }
    if (argc > 2) limitShow = atoi(argv[2]);

    ifstream file(argv[1], ios::binary | ios::ate);
    if (!file) {
        cout << "Cannot open " << argv[1] << endl;
        return 1;
    }
    size_t size = (size_t)file.tellg();
    file.seekg(0);
    if (size < 24) {
        cout << "File is too small to be a capture" << endl;
        return 1;
    }
    vector<uint8_t> buf(size);
    file.read((char*)&buf[0], size);

    uint32_t magic = le32(&buf[0]);

    if (magic == 0x0A0D0D0A) {
        vector<int> linkTypes;
        size_t pos = 0;
        while (pos + 12 <= size) {
            uint32_t type = le32(&buf[pos]);
            size_t blockLen = le32(&buf[pos + 4]);
            if (blockLen < 12 || blockLen > size - pos) break;

            if (type == 0x0A0D0D0A) {
                if (le32(&buf[pos + 8]) != 0x1A2B3C4D) {
                    cout << "Big endian capture is not supported" << endl;
                    return 1;
                }
                linkTypes.clear();
            } else if (type == 1 && blockLen >= 20) {
                linkTypes.push_back(le32(&buf[pos + 8]) & 0xFFFF);
            } else if (type == 6 && blockLen >= 32) {
                uint32_t iface = le32(&buf[pos + 8]);
                size_t capLen = le32(&buf[pos + 20]);
                if (iface < linkTypes.size() && capLen <= blockLen - 32)
                    analyze(&buf[pos + 28], (int)capLen, linkTypes[iface]);
            }
            pos += blockLen;
        }
    } else if (magic == 0xA1B2C3D4 || magic == 0xA1B23C4D) {
        int linkType = le32(&buf[20]) & 0xFFFF;
        size_t pos = 24;
        while (pos + 16 <= size) {
            size_t capLen = le32(&buf[pos + 8]);
            if (capLen > size - pos - 16) break;
            analyze(&buf[pos + 16], (int)capLen, linkType);
            pos += 16 + capLen;
        }
    } else {
        cout << "Not a pcap / pcapng file" << endl;
        return 1;
    }

    printf("\n========== Summary of %s ==========\n", argv[1]);
    printf("  Total packets   : %d\n", total);
    printf("  Ethernet frames : %d\n", ethernetCount);
    printf("  IPv4 packets    : %d\n", ipCount);
    printf("  TCP segments    : %d\n", tcpCount);
    printf("  UDP datagrams   : %d\n", udpCount);
    return 0;
}
