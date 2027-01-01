#pragma once
#include <list>

/* NOTE: 
    1.The name perceptron is too long and boring, i prefer a shorter name which might be used for later versions.
        The name im proposing is MPRU - Mono Perceptive Reactive Unit, for a single perceptron and
        PRUNET for an entire network. 
    2. The class Perceptron is old and will not work as a part of a network only by itself. For making it work you need
        to use it's direct offspring named MPRU. The MPRU carries all the functionalities, the only difference being 
        that coupling is now easier and it can also train itself in a backpropagation mode, meaning the training now 
        also helps the other MPRU's in the PRUNET. 
*/


// Perceptron class that imitates the functionality of a neuron based on weight procents
// Note: Current class is not capable of solving non linear problems and only. For non linear problems please use a network of  
class Perceptron
{
    unsigned int nx=0; //Number of entries
    
    double spark_th=0; // Thershold
    double *w=0; //Neuron weights
    
    
    bool is_training = false; // Marks if the perceptron is training right now
    bool is_own_memory_weight = false; // Marks if the memory at which the poitner points is allocated by the perceptron or another process
    bool train_successfull = false ; // Marks if the training function was successfull or not
    bool is_answer_valid = false; // Perceptron's answer validity
    bool is_trained_enough = false; 

    public: 
    // Constructors
    Perceptron();
    Perceptron(int nx, double *w, double threshold, bool deep_copy);
    Perceptron(const Perceptron&) = delete;
    Perceptron& operator=(const Perceptron&) = delete;

    // Functions
    void train_perceptron_probability(double *data, unsigned int size);
    double ask_perceptron_probability(double *inputs);
    double get_weight(unsigned int i);
    double get_threshold();
    unsigned char perceptron_state();

    // Destructors
    ~Perceptron();
};

// MPRU is a better version of Perceptron which contains a method that helps it train itself
// in a backprop environment. 
class MPRU : Perceptron
{

    
    public: 
    // Constructors
    MPRU():Perceptron(){};
    MPRU(int nx, double *w, double threshold, bool deep_copy):Perceptron(nx,w,threshold,deep_copy){};
    MPRU(const Perceptron&) = delete;
    MPRU& operator=(const MPRU&) = delete;

    void back_propagation_train();
    
    
    // Destructors
    ~MPRU(){};

};

// First and only class that represents a real working model network (also called a neural network)
class PRUNET
{
    std::list<std::list<MPRU>> network;

    public: 
};