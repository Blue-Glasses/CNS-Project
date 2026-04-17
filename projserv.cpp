#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <random>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <boost/asio.hpp>

using namespace std;
using boost::asio::ip::tcp;

void print_header(const string& text) { cout << "\n\033[1;36m=== " << text << " ===\033[0m\n"; }
void print_step(const string& phase, const string& detail) { cout << "\033[1;35m[" << phase << "]\033[0m " << detail << endl; }
void print_key(const string& label, const string& key) { cout << "  \033[1;33m" << left << setw(35) << label << " :\033[0m \033[1;32m" << key << "\033[0m\n"; }

string custom_hash(const string& input) {
    uint64_t h = 14695981039346656037ULL;
    for (char c : input) { h ^= (uint64_t)c; h *= 1099511628211ULL; }
    stringstream ss; ss << hex << h; return ss.str();
}

class FibonacciLWE {
    int Q = 3329; 
public:
    string compute_shared_secret(int seed) {
        mt19937 gen(seed);
        uniform_int_distribution<int> dist(0, Q-1);
        
        long long f0 = dist(gen), f1 = dist(gen);
        long long secret_s = dist(gen);
        long long noise_e = dist(gen) % 5;
        
        long long fn = 0;
        for(int i = 0; i < 256; i++) {
            fn = (f0 + f1) % Q;
            f0 = f1;
            f1 = fn;
        }
        
        long long b = (fn * secret_s + noise_e) % Q;
        return to_string(b);
    }
};

class BraidGroupExchange {
public:
    string compute_shared_secret(int seed) {
        mt19937 gen(seed);
        uint64_t public_braid = gen();
        uint64_t private_right_twist = 7721; 
        
        uint64_t knotted_state = (public_braid << 3) ^ (public_braid >> 5);
        knotted_state *= private_right_twist;
        
        return to_string(knotted_state);
    }
};

class ChaoticRule30Cipher {
    double chaotic_state;
    uint64_t cell_state;
public:
    ChaoticRule30Cipher(string k) {
        cell_state = stoull(custom_hash(k).substr(0, 15), nullptr, 16);
        chaotic_state = 0.5; 
    }

    uint8_t rule30(uint8_t L, uint8_t C, uint8_t R) {
        return L ^ (C | R); 
    }

    string transform(string data) {
        if (data.empty()) return "";
        string final_result = data;
        size_t block_size = 256; 

        for (size_t offset = 0; offset < data.length(); offset += block_size) {
            size_t current_chunk = min(block_size, data.length() - offset);
            
            for (size_t i = 0; i < current_chunk; ++i) {
                uint8_t L = (cell_state >> 2) & 1;
                uint8_t C = (cell_state >> 1) & 1;
                uint8_t R = cell_state & 1;
                
                uint8_t keystream_byte = rule30(L, C, R) * 255; 
                final_result[offset + i] ^= keystream_byte;
                
                cell_state = (cell_state << 1) ^ keystream_byte; 
            }

            chaotic_state = 3.99 * chaotic_state * (1.0 - chaotic_state);
            cell_state ^= (uint64_t)(chaotic_state * 1000000); 
            
            if(offset % (block_size * 50) == 0) { 
                cout << "\033[1;30m[*] Logistic Ratchet Triggered: State evolved chaotically.\033[0m\n";
            }
        }
        return final_result;
    }
};

void run_destination() {
    try {
        print_header("RECEIVER: EXPERIMENTAL CRYPTO NODE");
        boost::asio::io_context io;
        tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), 9999));
        print_step("NET", "Binding to Port 9999. Awaiting Peer...");
        tcp::socket socket(io);
        acceptor.accept(socket);

        random_device rd; mt19937 gen(rd());
        int public_seed = uniform_int_distribution<int>(1000, 9999)(gen);
        boost::asio::write(socket, boost::asio::buffer(to_string(public_seed)));

        FibonacciLWE flwe; BraidGroupExchange braid;
        string q_secret = flwe.compute_shared_secret(public_seed);
        string c_secret = braid.compute_shared_secret(public_seed);
        string master_key = custom_hash(q_secret + c_secret);

        print_header("EXPERIMENTAL ALGORITHMIC BINDING");
        print_key("FM-LWE Fibonacci Lattice State", q_secret);
        print_key("Braid Group Commutator Knot", c_secret);
        print_key("Root Cellular Key", "0x" + master_key);

        // --- METADATA HEADER IMPLEMENTATION ---
        vector<char> header_buf(256);
        boost::asio::read(socket, boost::asio::buffer(header_buf, 256));
        string orig_filename(header_buf.data()); 
        print_step("NET", "Incoming Payload Identified: " + orig_filename);

        string encrypted_content;
        vector<char> buffer(8192);
        boost::system::error_code error;
        while (size_t len = socket.read_some(boost::asio::buffer(buffer), error)) {
            encrypted_content.append(buffer.data(), len);
            if (error == boost::asio::error::eof) break;
        }

        print_header("DECRYPTING RULE-30 STREAM");
        ChaoticRule30Cipher cipher(master_key);
        string decrypted = cipher.transform(encrypted_content); 
        
        string save_path = "secure_" + orig_filename;
        ofstream outfile(save_path, ios::binary);
        outfile << decrypted;
        
        cout << "\n\033[1;32m[SUCCESS] File Restored to Disk as: " << save_path << "\033[0m\n" << endl;

    } catch (exception& e) { cerr << "[ERROR] " << e.what() << endl; }
}

int main() { run_destination(); return 0; }