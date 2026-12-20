#include <iostream>
#include <unordered_map>
#include <string>
#include <mutex>
#include <atomic>
#include <utility>
#include <stdexcept>
#include <optional>
#include <thread>
#include <vector>
#include <memory>

namespace TicketRush
{
    class Wallet
    {
    private:
        double balance = 0.0;
        mutable std::mutex mtx;

    public:
        Wallet(double inital_bal)
        {
            if (inital_bal < 0.0)
                throw std::invalid_argument("Inital balance can't be negative.");

            balance = inital_bal;
        }

        double get_balance() const
        {
            std::lock_guard<std::mutex> lock(mtx);

            return balance;
        }

        friend void transfer(Wallet& from, Wallet& to, double amount);
    };

    void transfer(Wallet& from, Wallet& to, double amount)
    {
        if (&from == &to)
            return;

        if (amount <= 0)
            throw std::invalid_argument("Amount can't be negative or zero.");

        std::scoped_lock lock(from.mtx, to.mtx);

        if (from.balance < amount)
            throw std::runtime_error("Insufficient balance.");

        from.balance -= amount;
        to.balance += amount;
    }

    struct Fan
    {
        std::string fan_id;
        std::optional<int> ticket = std::nullopt;
        Wallet& wallet;
    };

    class TicketIdGenerator
    {
    private:
        // For single CPU cycle operation
        std::atomic<int> next_id{1001};

    public:
        // Automatically return the current ID and increment in the same CPU cycle
        int generate()
        {
            return next_id.fetch_add(1);
        }

        // Return the current value of id (getting incremented by 1) and subtract from the inital value to get the count
        int total_issued() const
        {
            return next_id.load() - 1001;
        }
    };

    class SeatInventory
    {
    private:
        std::unordered_map<std::string, std::optional<Fan>> seats; // Mapping seat ids with Fans, nullopt means seat available
        mutable std::mutex mtx;
        TicketIdGenerator id_gen;

    public:
        void add_seat(const std::string &seat_id)
        {
            std::lock_guard<std::mutex> lock(mtx);

            seats[seat_id] = std::nullopt;
        }

        bool book_seat(const std::string &seat_id, Fan fan, Wallet& organizer_wallet, double amount)
        {
            std::lock_guard<std::mutex> lock(mtx);

            auto it = seats.find(seat_id);

            if (it == seats.end())
                throw std::runtime_error("Seat with ID: " + seat_id + " not found.");

            if (it->second.has_value())
                return false;

            TicketRush::transfer(fan.wallet, organizer_wallet, amount);

            int ticket_id = id_gen.generate();
            fan.ticket = ticket_id;
            it->second.emplace(std::move(fan));
            std::cout << "[BOOKED] Ticket ID: " << ticket_id << " for Fan: " << it->second->fan_id << "\n";

            return true;
        }

        bool is_available(const std::string &seat_id) const
        {
            std::lock_guard<std::mutex> lock(mtx);

            auto it = seats.find(seat_id);

            if (it == seats.end())
                throw std::runtime_error("Seat with ID: " + seat_id + " not found.");

            if (it->second.has_value())
                return false;

            return true;
        }

        int get_tickets_issued() const
        {
            return id_gen.total_issued();
        }
    };
}

int main()
{
    /* Test 1: 10 threads racing for 1 VIP seat */

    // Create a hall of seats
    TicketRush::SeatInventory hall;
    hall.add_seat("VIP-1");
    TicketRush::Wallet organizer(0.0);

    // Create a vector of 10 threads representing 10 users rushing to buy the same seat
    std::atomic success_count(0);
    std::vector<std::thread> booking_threads;
    booking_threads.reserve(10);

    // Give each fan their own wallet
    std::vector<std::unique_ptr<TicketRush::Wallet>> fan_wallets;
    fan_wallets.reserve(10);

    for (int i = 0; i < 10; i++)
        fan_wallets.push_back(std::make_unique<TicketRush::Wallet>(500.0));

    // Book seats for each fan
    for (int j = 0; j < 10; j++)
    {
        // Create the threads and run them immediately
        booking_threads.emplace_back([&, j]() {
            TicketRush::Fan fan{"User-" + std::to_string(j), std::nullopt, *fan_wallets[j]};
            
            bool success = hall.book_seat("VIP-1", std::move(fan), organizer, 250.0);
            if (success) success_count.fetch_add(1);
        });
    }

    // Pause main() until all the threads are finished to print the stats
    // Without this main would just continue running printing early as the main threads and those 10 threads run concurrently
    for (auto& t : booking_threads)
        t.join();

    std::cout << "Successful booking: " << success_count.load() << "\n";
    std::cout << "Tickets issued: " << hall.get_tickets_issued() << "\n";
    std::cout << "Organizer balance: " << organizer.get_balance() << "\n";

    /* Test 2: Deadlock free opposite direction transfers */

    TicketRush::Wallet alice(100.0);
    TicketRush::Wallet bob(200.0);

    std::thread t1([&]() {
        for (int i = 0; i < 50; ++i)
            TicketRush::transfer(alice, bob, 10);
    });

    std::thread t2([&]() {
        for (int i = 0; i < 50; ++i)
            TicketRush::transfer(bob, alice, 10);
    });

    t1.join();
    t2.join();

    std::cout << "Alice balance: " << alice.get_balance() << "\n";
    std::cout << "Bob balance: " << bob.get_balance() << "\n";

    return 0;
}