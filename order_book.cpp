#include <iostream>
#include <map>
#include <deque>
#include <iomanip>

class OrderBook {
public:
    enum class OrderType { Market, Limit, GoodTillCanceled, FillOrKill };
    enum class Side { Buy, Sell };

    struct Order {
        int id;
        OrderType type;
        Side side;
        double price;
        int quantity;
    };

private:
    std::map<double, std::deque<Order>, std::greater<double>> bids; // buy
    std::map<double, std::deque<Order>> asks;                       // sell

public:
    void addOrder(const Order& order) {
        if (order.side == Side::Buy)
            bids[order.price].push_back(order);
        else
            asks[order.price].push_back(order);
    }

    void matchOrder(Order order) {
        if (order.type == OrderType::FillOrKill && !canFullyFill(order)) {
            std::cout << "FOK Order ID " << order.id << " Canceled.\n";
            return;
        }

        if (order.side == Side::Buy)
            matchBuy(order);
        else
            matchSell(order);
    }

    bool canFullyFill(const Order& order) {
        int required = order.quantity;

        if (order.side == Side::Buy) 
        {
            for (auto it = asks.begin(); it != asks.end(); ++it) {
                double price = it->first;
                auto &queue = it->second;

                if (order.type == OrderType::Limit && price > order.price)
                    break;

                for (auto &ask : queue) {
                    required -= ask.quantity;
                    if (required <= 0) return true;
                }
            }
        }
        else 
        {
            for (auto it = bids.begin(); it != bids.end(); ++it) {
                double price = it->first;
                auto &queue = it->second;

                if (order.type == OrderType::Limit && price < order.price)
                    break;

                for (auto &bid : queue) {
                    required -= bid.quantity;
                    if (required <= 0) return true;
                }
            }
        }

        return false;
    }

    void matchBuy(Order &order) {
        while (order.quantity > 0 && !asks.empty()) {
            auto bestAsk = asks.begin();
            double price = bestAsk->first;
            auto &queue = bestAsk->second;

            if (order.type != OrderType::Market && price > order.price)
                break;

            while (!queue.empty() && order.quantity > 0) {
                auto &askOrder = queue.front();

                int traded = std::min(order.quantity, askOrder.quantity);
                order.quantity -= traded;
                askOrder.quantity -= traded;

                std::cout << "Trade: BUY " << traded << " @ " << price
                          << " (Order " << order.id << " matched with "
                          << askOrder.id << ")\n";

                if (askOrder.quantity == 0)
                    queue.pop_front();
            }

            if (queue.empty())
                asks.erase(bestAsk);
        }

        if (order.quantity > 0 &&
            (order.type == OrderType::Limit || order.type == OrderType::GoodTillCanceled))
            addOrder(order);
    }

    void matchSell(Order &order) {
        while (order.quantity > 0 && !bids.empty()) {
            auto bestBid = bids.begin();
            double price = bestBid->first;
            auto &queue = bestBid->second;

            if (order.type != OrderType::Market && price < order.price)
                break;

            while (!queue.empty() && order.quantity > 0) {
                auto &bidOrder = queue.front();

                int traded = std::min(order.quantity, bidOrder.quantity);
                order.quantity -= traded;
                bidOrder.quantity -= traded;

                std::cout << "Trade: SELL " << traded << " @ " << price
                          << " (Order " << order.id << " matched with "
                          << bidOrder.id << ")\n";

                if (bidOrder.quantity == 0)
                    queue.pop_front();
            }

            if (queue.empty())
                bids.erase(bestBid);
        }

        if (order.quantity > 0 &&
            (order.type == OrderType::Limit || order.type == OrderType::GoodTillCanceled))
            addOrder(order);
    }

    void printBook() const {
        std::cout << "\n----- ORDER BOOK -----\n";

        std::cout << "\nSELL ORDERS:\n";
        for (auto it = asks.begin(); it != asks.end(); ++it) {
            for (auto &o : it->second)
                printOrder(o);
        }

        std::cout << "\nBUY ORDERS:\n";
        for (auto it = bids.begin(); it != bids.end(); ++it) {
            for (auto &o : it->second)
                printOrder(o);
        }

        std::cout << "-----------------------\n";
    }

    void printOrder(const Order& o) const {
        std::cout << "ID " << o.id
                  << " | " << (o.side == Side::Buy ? "BUY " : "SELL ")
                  << o.quantity << " @ " << o.price
                  << " [" << orderTypeToString(o.type) << "]\n";
    }

    std::string orderTypeToString(OrderType t) const {
        if (t == OrderType::Market) return "Market";
        if (t == OrderType::Limit) return "Limit";
        if (t == OrderType::GoodTillCanceled) return "GTC";
        if (t == OrderType::FillOrKill) return "FOK";
        return "";
    }
};

int main() {
    OrderBook book;

    book.matchOrder({1, OrderBook::OrderType::Market, OrderBook::Side::Buy, 0, 10});
    book.matchOrder({2, OrderBook::OrderType::Limit, OrderBook::Side::Sell, 101, 20});
    book.matchOrder({3, OrderBook::OrderType::Limit, OrderBook::Side::Sell, 99, 5});
    book.matchOrder({4, OrderBook::OrderType::Market, OrderBook::Side::Sell, 0, 15});
    book.matchOrder({5, OrderBook::OrderType::GoodTillCanceled, OrderBook::Side::Buy, 102, 10});
    book.matchOrder({6, OrderBook::OrderType::FillOrKill, OrderBook::Side::Sell, 100, 8});
    book.matchOrder({7, OrderBook::OrderType::FillOrKill, OrderBook::Side::Buy, 99, 12});
    book.matchOrder({8, OrderBook::OrderType::FillOrKill, OrderBook::Side::Buy, 101, 8});

    book.printBook();
    return 0;
}
