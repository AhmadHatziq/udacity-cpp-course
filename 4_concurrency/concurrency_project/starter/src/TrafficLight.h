#ifndef TRAFFICLIGHT_H
#define TRAFFICLIGHT_H

#include <mutex>
#include <deque>
#include <condition_variable>
#include "TrafficObject.h"

enum TrafficLightPhase
{
    red,
    green
};

// forward declarations to avoid include cycle
class Vehicle;

// TODO: FP.3 Define a class „MessageQueue“ which has the public methods send and receive. 
// Send should take an rvalue reference of type TrafficLightPhase whereas receive should return this type. 
// Also, the class should define an std::dequeue called _queue, which stores objects of type TrafficLightPhase. 
// Also, there should be an std::condition_variable as well as an std::mutex as private members. 

// Template class accepts any type as input as is more generic 
template <class T>
class MessageQueue
{
public:

    // Send method - Takes rvalue reference of type T (intended to be TrafficLightPhase), returns void type 
    // The '&&' ensures declares an rvalue reference parameter, which accepts temporary or existing objects for moving (using std::move())
    // The rvalue reference enables move semantics. 
    // Other similar syntaxes: 
    //      int* ptr = &x;     // & obtains the memory address of x
    //      int& ref = x;      // & declares an lvalue reference
    //      int&& rref = 10;   // && declares an rvalue reference
    void send(T&& messageToSend);

    // Receive method - Returns an object of type T by value. 
    // T is intended to be TrafficLightPhase 
    T receive(); 

private:

    // Double ended queue intended to store messages of type T 
    std::deque<T> _queue; 

    // Mutex to support concurrency 
    std::mutex _mutex; 

    // Condition variable to support receiving threads when the queue is empty & notify them when new messages are available 
    std::condition_variable _condition; 
    
};

// TODO: FP.1 : Define a class „TrafficLight“ which is a child class of TrafficObject. 
// The class shall have the public methods „void waitForGreen()“ and „void simulate()“ 
// as well as „TrafficLightPhase getCurrentPhase()“, where TrafficLightPhase is an enum that 
// can be either „red“ or „green“. Also, add the private method „void cycleThroughPhases()“. 
// Furthermore, there shall be the private member _currentPhase which can take „red“ or „green“ as its value. 

class TrafficLight : public TrafficObject // Use public inheritance 
{
public:
    // constructor / desctructor
    TrafficLight(); 

    // getters / setters

    // typical behaviour methods

    void waitForGreen();
    void simulate() override;

    // Returns current phase via enum object 
    TrafficLightPhase getCurrentPhase();

private:
    // typical behaviour methods

    // Private member var to track current traffic light phase 
    TrafficLightPhase _currentPhase; 

    // Private member method to cycle through the phases
    void cycleThroughPhases(); 

    // TODO: FP.4b : create a private member of type MessageQueue for messages of type TrafficLightPhase 
    // and use it within the infinite loop to push each new TrafficLightPhase into it by calling 
    // send in conjunction with move semantics.
    MessageQueue<TrafficLightPhase> _messageQueue; 

    std::condition_variable _condition;
    std::mutex _mutex;
};

#endif