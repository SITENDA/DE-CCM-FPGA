
% function  ccs_BA(FN)
function [bestsol,fmin]= BA_func(fhd,Dimension,Particle_Number,Max_Gen,VRmin,VRmax,varargin)
% Max_iter=20;            % maximum generations
N=Particle_Number;                   %BAT numbers
% dim=10;
% lb=-2*zeros(1,dim);
% ub=2*ones(1,dim);
Fmax=2;                 %maximum frequency
Fmin=0;                 %minimum frequency
A=rand(N,1);            %loudness for each BAT
r=rand(N,1);            %pulse emission rate for each BAT
alpha=0.5;              %constant for loudness update
gamma=0.5;              %constant for emission rate update
ro=0.001;                 %initial pulse emission rate

% [down,up,dim]=test_functions_range(FN); % Text function range

% Simple Bound of Search dimension
nd=Dimension;
if size(VRmax,2)==1
    lb=VRmin*ones(1,nd);
    ub=VRmax*ones(1,nd);
else
    lb=VRmin;
    ub=VRmax;
end

% Initializing arrays
F=zeros(N,1);           % Frequency
v=zeros(N,Dimension);           % Velocities
% Initialize the population
x=initializationb(N,Dimension,ub,lb);
% Convergence_curve=zeros(1,Max_iter);
%calculate the initial solution for initial positions

for ii=1:N
%     fitness(ii)=fobj(x(ii,:));
%     fitness(ii)=test_functions(x(ii,:),FN,dim);
    [fitness(ii),IND] = min(feval(fhd,x(ii,:)',varargin{:}));
end

[fmin,index]=min(fitness);          %find the initial best fitness value,
bestsol=x(index,:);                 %find the initial best solution for best fitness value

iter=1;             % start the loop counter
count=1;
value_BA(count)=fmin;
for cc = 2:Max_Gen                               %start the loop for iterations
    count=count+1;
    for ii = 1:N
        F(ii)=Fmin+(Fmax-Fmin)*rand;              %randomly chose the frequency
        v(ii,:)=v(ii,:)+(x(ii,:)-bestsol)*F(ii);  %update the velocity
        x(ii,:)=x(ii,:)+v(ii,:);                  %update the BAT position
        %         x(ii,:)=round(x(ii,:));
        % Apply simple bounds/limits
        Flag4up=x(ii,:)>ub;
        Flag4low=x(ii,:)<lb;
        x(ii,:)=(x(ii,:).*(~(Flag4up+Flag4low)))+ub.*Flag4up+lb.*Flag4low;
        %check the condition with r
        if rand>r(ii)
            % The factor 0.001 limits the step sizes of random walks
            %               x(ii,:)=bestsol+0.001*randn(1,dim);
            eps=-1+(1-(-1))*rand;
            x(ii,:)=bestsol+eps*mean(A);
        end
%         fitnessnew=fobj(x(ii,:));  % calculate the objective function
%         fitnessnew=test_functions(x(ii,:),FN,dim);
        [fitnessnew,IND] = min(feval(fhd,x(ii,:)',varargin{:}));
        % Update if the solution improves, or not too loud
        if (fitnessnew<=fitness(ii)) && (rand<A(ii)) 
            
            fitness(ii)=fitnessnew;
            A(ii)=alpha*A(ii);
            r(ii)=ro*(1-exp(-gamma*iter));
        end
        if fitnessnew<=fmin
            bestsol=x(ii,:);
            fmin=fitnessnew;
        end
        
    end
%     Convergence_curve(iter)=  fmin;
    value_BA(count)=fmin;
    
    iter=iter+1;                                  % update the while loop counter
end
%
disp(strcat('cfo_value_BA : Total number of iterations=',num2str(count)));
save('BA.mat','value_BA');
% [bestfit]=(fmin);
% BestPositions=bestsol;

end
% This function initialize the first population of search agents
function x=initializationb(N,dim,ub,lb)

Boundary_no= size(ub,2); % numnber of boundaries

% If the boundaries of all variables are equal and user enter a signle
% number for both ub and lb
if Boundary_no==1
    x=rand(N,dim).*(ub-lb)+lb;
end

% If each variable has a different lb and ub
if Boundary_no>1
    for i=1:dim
        ub_i=ub(i);
        lb_i=lb(i);
        x(:,i)=rand(N,1).*(ub_i-lb_i)+lb_i;
    end
end
end
